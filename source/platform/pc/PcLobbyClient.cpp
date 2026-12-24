#include "platform/pc/PcLobbyClient.hpp"

#include "platform/pc/PcAccount.hpp"
#include "platform/pc/PcDebug.hpp"
#include "platform/pc/PcDedicated.hpp"
#include "platform/pc/PcLanTransport.hpp"
#include "platform/pc/PcLobbyProtocol.hpp"

#include "game/core/CriticalSection.hpp"
#include "game/core/GameSettings.hpp"
#include "platform/wiiu/CProfile.hpp"
#include "platform/wiiu/C4JThreadImpl.hpp"

#include <algorithm>
#include <deque>
#include <stdio.h>
#include <string.h>

namespace
{
const unsigned int kPollMilliseconds = 250;
const unsigned long long kKeepAliveNanoseconds = 15000ULL * 1000000ULL;
const unsigned long long kSilenceNanoseconds = 45000ULL * 1000000ULL;
const unsigned int kReconnectMilliseconds = 5000;
const unsigned int kRefusedRetryMilliseconds = 30000;
const unsigned int MAX_FRAME = 1024 * 1024;

struct RelayedSocket
{
    PcOsSocket socket;
    unsigned int address;
    PcVerifiedIdentities verified;
};

struct LobbyHello
{
    bool hasChallenge;
    unsigned char challenge[kLobbyChallengeSize];
    unsigned short version;
};

bool ParseLobbyHello(const std::vector<unsigned char>& frame, LobbyHello* hello);

struct Client
{
    unsigned int address;
    unsigned short port;
    unsigned long long stationId;
    PcOsSocket initialSocket;
    LobbyHello initialHello;
    volatile bool stop;
    bool threadless;
};

struct Shared
{
    Shared() { InitializeCriticalSection(&lock); }
    OSFastMutex lock;
};

OSFastMutex& Mutex()
{
    static Shared shared;
    return shared.lock;
}

Client* s_current = 0;
EPcLobbyState lobbyState = ePcLobby_Off;
std::wstring s_refusal;
std::wstring s_linkCode;
std::wstring s_linkText;
std::wstring lceBot;
unsigned int lceOffers = 0;
std::string lceName;
bool lceNameWaiting = false;
std::vector<PcLobbyWorld> s_worlds;
std::vector<PcLobbyFriend> friends;
unsigned int friendsRevision = 0;
std::vector<PcLobbyFriend> requests;
unsigned int requestsRevision = 0;
std::vector<std::vector<unsigned char> > outgoing;
std::wstring notice;
bool hasNotice = false;
unsigned int wantedAddress = 0;
std::vector<unsigned short> wantedPorts;
unsigned int s_revision = 0;
unsigned long long s_secret = 0;
std::vector<unsigned char> s_hosted;
unsigned char s_hostedVisibility = kVisibilityPublic;
unsigned int s_hostedRevision = 0;
std::deque<RelayedSocket> s_relayed;
unsigned short lobbyVersion = 0;
unsigned int scoresAsked = 0;
unsigned int scoresNext = 1;
int scoresResult = 0;
std::vector<PcLobbyScore> scoresRows;
unsigned int scoresTotal = 0;

void Lock()
{
    EnterCriticalSection(&Mutex());
}

void Unlock()
{
    LeaveCriticalSection(&Mutex());
}

void PutU16(std::vector<unsigned char>* out, unsigned int v)
{
    out->push_back((unsigned char)v);
    out->push_back((unsigned char)(v >> 8));
}

void PutU32(std::vector<unsigned char>* out, unsigned int v)
{
    PutU16(out, v & 0xFFFF);
    PutU16(out, v >> 16);
}

void PutU64(std::vector<unsigned char>* out, unsigned long long v)
{
    PutU32(out, (unsigned int)v);
    PutU32(out, (unsigned int)(v >> 32));
}

unsigned int GetU32(const unsigned char* in)
{
    return (unsigned int)in[0] | ((unsigned int)in[1] << 8)
           | ((unsigned int)in[2] << 16) | ((unsigned int)in[3] << 24);
}

unsigned long long GetU64(const unsigned char* in)
{
    return (unsigned long long)GetU32(in) | ((unsigned long long)GetU32(in + 4) << 32);
}

bool SendFrame(PcOsSocket sock, const std::vector<unsigned char>& frame)
{
    std::vector<unsigned char> buf;
    PutU32(&buf, (unsigned int)frame.size());
    buf.insert(buf.end(), frame.begin(), frame.end());
    return PcOsSocketSendAll(sock, &buf[0], buf.size());
}

bool ReceiveExactly(PcOsSocket sock, unsigned char* buf, unsigned int len)
{
    while (len > 0)
    {
        int got = PcOsSocketReceive(sock, buf, len);
        if (got <= 0)
            return false;
        buf += got;
        len -= (unsigned int)got;
    }
    return true;
}

bool ReceiveFrame(PcOsSocket sock, std::vector<unsigned char>* frame)
{
    unsigned char header[4];
    if (!ReceiveExactly(sock, header, sizeof(header)))
        return false;
    unsigned int len = GetU32(header);
    if (len > MAX_FRAME)
        return false;
    frame->resize(len);
    return len == 0 || ReceiveExactly(sock, &(*frame)[0], len);
}

std::string FormatAddress(const Client* c)
{
    char ip[32];
    PcOsFormatIPv4(c->address, ip, sizeof(ip));
    char buf[48];
    snprintf(buf, sizeof(buf), "%s:%u", ip, c->port);
    return buf;
}

bool ParseLobbyHello(const std::vector<unsigned char>& frame, LobbyHello* hello)
{
    hello->hasChallenge = false;
    hello->version = 0;
    if (frame.size() < kLobbyHelloSize || GetU32(&frame[0]) != kLobbyMagic)
        return false;
    const unsigned int version = frame[6] | (frame[7] << 8);
    hello->version = (unsigned short)version;
    if (version >= kLobbySignedVersion && frame.size() >= kLobbyChallengeOffset + kLobbyChallengeSize)
    {
        memcpy(hello->challenge, &frame[kLobbyChallengeOffset], kLobbyChallengeSize);
        hello->hasChallenge = true;
    }
    return true;
}

PcOsSocket ConnectControl(const Client* c, LobbyHello* outHello)
{
    PcOsSocket sock = PcOsTcpConnect(c->address, c->port);
    if (sock == kPcOsInvalidSocket)
        return sock;
    std::vector<unsigned char> hello;
    PutU32(&hello, kPcLanHelloMagic);
    PutU16(&hello, kPcLanProtocolVersion);
    PutU16(&hello, 0);
    PutU64(&hello, c->stationId);
    std::vector<unsigned char> reply;
    if (!SendFrame(sock, hello) || !ReceiveFrame(sock, &reply) || !ParseLobbyHello(reply, outHello))
    {
        PcOsSocketClose(sock);
        return kPcOsInvalidSocket;
    }
    return sock;
}

bool SendIdentity(PcOsSocket socket, const LobbyHello& hello)
{
    std::vector<unsigned char> frame(1, kLobbyIdentify);
    unsigned char uuid[16];
    PcAccountUuid(uuid);
    frame.insert(frame.end(), uuid, uuid + sizeof(uuid));
    std::string name = PcPlayerName();
    if (name.size() > 255)
        name.resize(255);
    frame.push_back(static_cast<unsigned char>(name.size()));
    frame.insert(frame.end(), name.begin(), name.end());
    if (hello.hasChallenge)
    {
        std::vector<unsigned char> message(kIdentityContext, kIdentityContext + sizeof(kIdentityContext) - 1);
        message.insert(message.end(), hello.challenge, hello.challenge + kLobbyChallengeSize);
        message.insert(message.end(), uuid, uuid + sizeof(uuid));
        unsigned char publicKey[32];
        unsigned char signature[64];
        if (PcAccountSign(&message[0], message.size(), publicKey, signature))
        {
            frame.insert(frame.end(), publicKey, publicKey + sizeof(publicKey));
            frame.insert(frame.end(), signature, signature + sizeof(signature));
            unsigned char features = kLobbyShowsLinkCode | kLobbyKnowsFriends | kLobbyKnowsRoster | LOBBY_LCEONLINE;
            if (PcIsDedicatedServer())
                features |= LOBBY_SERVER;
            frame.push_back(features);
            frame.push_back(static_cast<unsigned char>(kPcGuestIdentities));
            for (int guest = 1; guest <= kPcGuestIdentities; ++guest)
            {
                unsigned char guestUuid[16];
                PcGuestAccountUuid(guest, guestUuid);
                std::vector<unsigned char> guestMessage(kIdentityContext,
                                                        kIdentityContext + sizeof(kIdentityContext) - 1);
                guestMessage.insert(guestMessage.end(), hello.challenge, hello.challenge + kLobbyChallengeSize);
                guestMessage.insert(guestMessage.end(), guestUuid, guestUuid + sizeof(guestUuid));
                if (!PcGuestAccountSign(guest, &guestMessage[0], guestMessage.size(), publicKey, signature))
                    memset(signature, 0, sizeof(signature));
                frame.insert(frame.end(), guestUuid, guestUuid + sizeof(guestUuid));
                frame.insert(frame.end(), publicKey, publicKey + sizeof(publicKey));
                frame.insert(frame.end(), signature, signature + sizeof(signature));
            }
        }
    }
    return SendFrame(socket, frame);
}

void OpenRelay(const Client* client, unsigned int token, const PcVerifiedIdentities& verified)
{
    PcOsSocket socket = PcOsTcpConnect(client->address, client->port);
    if (socket == kPcOsInvalidSocket)
        return;
    std::vector<unsigned char> frame;
    PutU32(&frame, kRelayMagic);
    PutU16(&frame, kPcLanProtocolVersion);
    frame.push_back(kRelayAccept);
    frame.push_back(0);
    PutU32(&frame, token);
    PutU64(&frame, client->stationId);
    if (!SendFrame(socket, frame))
    {
        PcOsSocketClose(socket);
        return;
    }
    RelayedSocket relayed;
    relayed.socket = socket;
    relayed.address = client->address;
    relayed.verified = verified;
    Lock();
    if (s_current == client)
    {
        s_relayed.push_back(relayed);
        socket = kPcOsInvalidSocket;
    }
    Unlock();
    if (socket != kPcOsInvalidSocket)
        PcOsSocketClose(socket);
}

void HandleList(const Client* client, const std::vector<unsigned char>& frame)
{
    std::vector<PcLobbyWorld> worlds;
    if (frame.size() < 5)
        return;
    const bool flagged = frame[0] == kLobbyFriendList;
    const size_t header = flagged ? 9 : 8;
    unsigned int count = GetU32(&frame[1]);
    size_t position = 5;
    for (unsigned int index = 0; index < count && position + header <= frame.size(); ++index)
    {
        PcLobbyWorld world;
        world.id = GetU32(&frame[position]);
        if (flagged)
            world.flags = frame[position + 4];
        unsigned int size = GetU32(&frame[position + header - 4]);
        position += header;
        if (position + size > frame.size())
            break;
        world.sessionData.assign(frame.begin() + position, frame.begin() + position + size);
        position += size;
        worlds.push_back(world);
    }
    Lock();
    if (s_current == client)
    {
        s_worlds.swap(worlds);
        ++s_revision;
    }
    Unlock();
}

std::string FrameText(const std::vector<unsigned char>& frame, size_t start, size_t len);
std::wstring DecodeUtf8(const std::string& text);

void HandleRoster(const Client* client, const std::vector<unsigned char>& frame)
{
    std::vector<PcLobbyFriend> list;
    if (frame.size() < 3)
        return;
    int count = frame[1] | (frame[2] << 8);
    size_t pos = 3;
    for (int i = 0; i < count; i++)
    {
        if (pos + 2 > frame.size())
            break;
        PcLobbyFriend f;
        f.skin = 0;
        f.online = frame[pos] != 0;
        int len = frame[pos + 1];
        pos += 2;
        if (pos + len + 1 > frame.size())
            break;
        f.name = DecodeUtf8(FrameText(frame, pos, len));
        pos += len;
        len = frame[pos];
        pos += 1;
        if (pos + len > frame.size())
            break;
        f.discord = DecodeUtf8(FrameText(frame, pos, len));
        pos += len;
        if (pos < frame.size())
        {
            len = frame[pos];
            pos += 1;
            f.id = FrameText(frame, pos, len);
            pos += len;
        }
        if (pos + 4 <= frame.size())
        {
            f.skin = GetU32(&frame[pos]);
            pos += 4;
        }
        list.push_back(f);
    }
    Lock();
    if (s_current == client)
    {
        friends.swap(list);
        friendsRevision++;
    }
    Unlock();
}

void HandleRequests(const Client* client, const std::vector<unsigned char>& frame)
{
    std::vector<PcLobbyFriend> list;
    if (frame.size() < 3)
        return;
    int count = frame[1] | (frame[2] << 8);
    size_t pos = 3;
    for (int i = 0; i < count; i++)
    {
        PcLobbyFriend f;
        f.online = false;
        f.skin = 0;
        int len;
        if (pos + 1 > frame.size())
            break;
        len = frame[pos++];
        f.name = DecodeUtf8(FrameText(frame, pos, len));
        pos += len;
        if (pos + 1 > frame.size())
            break;
        len = frame[pos++];
        f.discord = DecodeUtf8(FrameText(frame, pos, len));
        pos += len;
        if (pos + 1 > frame.size())
            break;
        len = frame[pos++];
        f.id = FrameText(frame, pos, len);
        pos += len;
        if (pos + 4 > frame.size())
            break;
        f.skin = GetU32(&frame[pos]);
        pos += 4;
        list.push_back(f);
    }
    Lock();
    if (s_current == client)
    {
        requests.swap(list);
        requestsRevision++;
    }
    Unlock();
}

void HandleScores(const Client* client, const std::vector<unsigned char>& frame)
{
    if (frame.size() < 12)
        return;
    unsigned int request = GetU32(&frame[1]);
    int result = frame[5] == 0 ? 1 : -1;
    unsigned int total = GetU32(&frame[6]);
    int count = frame[10] | (frame[11] << 8);
    std::vector<PcLobbyScore> rows;
    size_t pos = 12;
    for (int i = 0; i < count; i++)
    {
        if (pos + 25 + kScoreCommentSize > frame.size())
            break;
        PcLobbyScore row;
        row.rank = GetU32(&frame[pos]);
        memcpy(row.uuid, &frame[pos + 4], 16);
        row.score = GetU32(&frame[pos + 20]);
        memcpy(row.comment, &frame[pos + 24], kScoreCommentSize);
        pos += 24 + kScoreCommentSize;
        int len = frame[pos];
        pos += 1;
        row.name = DecodeUtf8(FrameText(frame, pos, len));
        pos += len;
        rows.push_back(row);
    }
    Lock();
    if (s_current == client && request == scoresAsked && scoresResult == 0)
    {
        scoresRows.swap(rows);
        scoresTotal = total;
        scoresResult = result;
    }
    Unlock();
}

std::string EncodeUtf8(const std::wstring& text)
{
    std::string out;
    for (size_t i = 0; i < text.size(); i++)
    {
        unsigned int c = (unsigned int)text[i] & 0xFFFF;
        if (c < 0x80)
        {
            out += (char)c;
        }
        else if (c < 0x800)
        {
            out += (char)(0xC0 | (c >> 6));
            out += (char)(0x80 | (c & 0x3F));
        }
        else
        {
            out += (char)(0xE0 | (c >> 12));
            out += (char)(0x80 | ((c >> 6) & 0x3F));
            out += (char)(0x80 | (c & 0x3F));
        }
    }
    return out;
}

void SetStateLocked(EPcLobbyState state)
{
    lobbyState = state;
    if (state != ePcLobby_Connected)
    {
        if (!s_worlds.empty())
            ++s_revision;
        s_worlds.clear();
        if (!friends.empty())
            friendsRevision++;
        friends.clear();
        if (!requests.empty())
            requestsRevision++;
        requests.clear();
        if (scoresAsked != 0 && scoresResult == 0)
            scoresResult = -1;
    }
}

void SetState(const Client* c, EPcLobbyState state)
{
    Lock();
    if (s_current == c)
        SetStateLocked(state);
    Unlock();
}

std::string FrameText(const std::vector<unsigned char>& frame, size_t start, size_t len)
{
    if (start >= frame.size())
        return std::string();
    if (len > frame.size() - start)
        len = frame.size() - start;
    return std::string(frame.begin() + start, frame.begin() + start + len);
}

std::wstring DecodeUtf8(const std::string& text)
{
    std::wstring out;
    for (size_t i = 0; i < text.size();)
    {
        const unsigned char lead = (unsigned char)text[i];
        unsigned int cp = lead;
        size_t len = 1;
        if (lead >= 0xF0)
            len = 4;
        else if (lead >= 0xE0)
            len = 3, cp = lead & 0x0F;
        else if (lead >= 0xC0)
            len = 2, cp = lead & 0x1F;
        if (i + len > text.size())
            break;
        for (size_t j = 1; j < len && len < 4; ++j)
            cp = (cp << 6) | ((unsigned char)text[i + j] & 0x3F);
        out.push_back(len == 4 || (lead >= 0x80 && lead < 0xC0) ? L'?' : (wchar_t)cp);
        i += len;
    }
    return out;
}

void ShowLinkCode(Client* client, const std::vector<unsigned char>& frame)
{
    if (frame.size() < 2)
        return;
    const std::wstring code = DecodeUtf8(FrameText(frame, 2, frame[1]));
    const std::wstring text = DecodeUtf8(FrameText(frame, 2 + frame[1], frame.size()));
    Lock();
    if (s_current == client)
    {
        s_linkCode = code;
        s_linkText = text;
        SetStateLocked(ePcLobby_Linking);
    }
    Unlock();
    printf("[pc] lobby: link this identity with the code %s\n", FrameText(frame, 2, frame[1]).c_str());
    if (PcIsDedicatedServer())
        printf("[pc] lobby: %s\n", FrameText(frame, 2 + frame[1], frame.size()).c_str());
    fflush(stdout);
}

unsigned int RunConnection(Client* client, PcOsSocket socket, const LobbyHello& hello)
{
    if (!SendIdentity(socket, hello))
        return kReconnectMilliseconds;
    unsigned long long lastHeard = PcOsMonotonicNanoseconds();
    unsigned long long lastSent = lastHeard;
    unsigned int sentHosted = 0xFFFFFFFFu;
    bool wasHosting = false;
    bool welcomed = false;
    unsigned int sentSkin = 0xFFFFFFFFu;
    std::vector<unsigned char> frame;
    while (!client->stop)
    {
        int ready = PcOsSocketWaitReadable(socket, kPollMilliseconds);
        if (ready < 0)
        {
            printf("[pc] lobby: waiting for data failed\n");
            break;
        }
        unsigned long long now = PcOsMonotonicNanoseconds();
        if (ready > 0)
        {
            if (!ReceiveFrame(socket, &frame) || frame.empty())
            {
                printf("[pc] lobby: the lobby closed the connection\n");
                break;
            }
            static int s_framesLogged = 0;
            if (s_framesLogged < 40)
            {
                ++s_framesLogged;
                printf("[pc] lobby: got '%c' (%u bytes)\n", frame[0] >= 32 && frame[0] < 127 ? frame[0] : '?',
                       static_cast<unsigned int>(frame.size()));
                fflush(stdout);
            }
            lastHeard = now;
            switch (frame[0])
            {
            case kLobbyWelcome:
                if (frame.size() >= 9)
                {
                    Lock();
                    if (s_current == client)
                    {
                        s_secret = GetU64(&frame[1]);
                        lobbyVersion = hello.version;
                        SetStateLocked(ePcLobby_Connected);
                    }
                    Unlock();
                    welcomed = true;
                    printf("[pc] lobby: joined the session at %s\n", FormatAddress(client).c_str());
                    fflush(stdout);
                }
                break;
            case kLobbyRefused:
            {
                std::wstring reason = DecodeUtf8(FrameText(frame, 1, frame.size()));
                Lock();
                if (s_current == client)
                {
                    s_refusal = reason;
                    SetStateLocked(ePcLobby_Refused);
                }
                Unlock();
                printf("[pc] lobby: %s refused this game\n", FormatAddress(client).c_str());
                fflush(stdout);
                return kRefusedRetryMilliseconds;
            }
            case kLobbyLinkCode:
                if (!welcomed)
                    ShowLinkCode(client, frame);
                break;
            case LOBBY_LCEONLINE_BOT:
                if (!welcomed && frame.size() >= 2)
                {
                    std::wstring bot = DecodeUtf8(FrameText(frame, 2, 2 + frame[1]));
                    Lock();
                    if (s_current == client)
                    {
                        lceBot = bot;
                        lceOffers++;
                        lceNameWaiting = false;
                    }
                    Unlock();
                }
                break;
            case kLobbyList:
            case kLobbyFriendList:
                HandleList(client, frame);
                break;
            case kLobbyRoster:
                HandleRoster(client, frame);
                break;
            case kLobbyRequests:
                HandleRequests(client, frame);
                break;
            case kLobbyScores:
                HandleScores(client, frame);
                break;
            case kLobbyNotice:
            {
                std::wstring text = DecodeUtf8(FrameText(frame, 1, frame.size()));
                Lock();
                if (s_current == client)
                {
                    notice = text;
                    hasNotice = true;
                }
                Unlock();
                break;
            }
            case kLobbyOpen:
                if (frame.size() >= 5)
                {
                    PcVerifiedIdentities verified;
                    if (frame.size() >= 21)
                    {
                        memcpy(verified.uuids[0], &frame[5], 16);
                        verified.count = 1;
                        const unsigned int extra = frame.size() >= 22 ? frame[21] : 0;
                        for (unsigned int index = 0; index < extra && verified.count < 4
                                                     && 22 + (index + 1) * 16 <= frame.size();
                             ++index)
                            memcpy(verified.uuids[verified.count++], &frame[22 + index * 16], 16);
                    }
                    OpenRelay(client, GetU32(&frame[1]), verified);
                }
                break;
            default:
                break;
            }
        }
        if (now - lastHeard > kSilenceNanoseconds)
            break;
        if (!welcomed)
        {
            Lock();
            std::string name;
            bool send = lceNameWaiting && s_current == client;
            if (send)
                name = lceName;
            lceNameWaiting = false;
            Unlock();
            if (send)
            {
                std::vector<unsigned char> f(1, LOBBY_LCEONLINE_CLAIM);
                f.insert(f.end(), name.begin(), name.end());
                if (!SendFrame(socket, f))
                    break;
            }
            continue;
        }
        Lock();
        const unsigned int hostedRevision = s_hostedRevision;
        std::vector<unsigned char> hosted = s_hosted;
        const unsigned char visibility = s_hostedVisibility;
        Unlock();
        if (hostedRevision != sentHosted)
        {
            if (!hosted.empty())
            {
                std::vector<unsigned char> visibilityFrame(1, kLobbyVisibility);
                visibilityFrame.push_back(visibility);
                if (!SendFrame(socket, visibilityFrame))
                    break;
            }
            if (!hosted.empty() || wasHosting)
            {
                std::vector<unsigned char> update(1, hosted.empty() ? kLobbyStopHosting : kLobbyHosting);
                update.insert(update.end(), hosted.begin(), hosted.end());
                if (!SendFrame(socket, update))
                    break;
                lastSent = now;
            }
            wasHosting = !hosted.empty();
            sentHosted = hostedRevision;
        }
        unsigned int skin = GameSettings::PcStoredSkinId(gProfile != NULL ? gProfile->GetPrimaryPad() : -1);
        if (skin != sentSkin)
        {
            std::vector<unsigned char> skinFrame(1, kLobbySkin);
            PutU32(&skinFrame, skin);
            if (!SendFrame(socket, skinFrame))
                break;
            sentSkin = skin;
        }
        Lock();
        std::vector<std::vector<unsigned char> > toSend;
        if (s_current == client)
            toSend.swap(outgoing);
        Unlock();
        bool sendFailed = false;
        for (size_t i = 0; i < toSend.size() && !sendFailed; i++)
            sendFailed = !SendFrame(socket, toSend[i]);
        if (sendFailed)
            break;
        if (now - lastSent > kKeepAliveNanoseconds)
        {
            if (!SendFrame(socket, std::vector<unsigned char>(1, kLobbyKeepAlive)))
                break;
            lastSent = now;
        }
    }
    if (!client->stop)
    {
        printf("[pc] lobby: lost the session at %s\n", FormatAddress(client).c_str());
        fflush(stdout);
    }
    return kReconnectMilliseconds;
}

int ThreadProc(void* arg)
{
    Client* c = static_cast<Client*>(arg);
    PcOsSocket sock = c->initialSocket;
    LobbyHello hello = c->initialHello;
    while (!c->stop)
    {
        if (sock == kPcOsInvalidSocket)
            sock = ConnectControl(c, &hello);
        unsigned int delay = kReconnectMilliseconds;
        if (sock != kPcOsInvalidSocket)
        {
            delay = RunConnection(c, sock, hello);
            PcOsSocketClose(sock);
            sock = kPcOsInvalidSocket;
        }
        if (c->stop)
            break;
        Lock();
        if (s_current == c && lobbyState != ePcLobby_Refused)
            SetStateLocked(ePcLobby_Connecting);
        Unlock();
        for (unsigned int ms = 0; ms < delay && !c->stop; ms += kPollMilliseconds)
            PcOsSleepMilliseconds(kPollMilliseconds);
        Lock();
        if (s_current == c && lobbyState == ePcLobby_Refused)
            SetStateLocked(ePcLobby_Connecting);
        Unlock();
    }
    if (sock != kPcOsInvalidSocket)
        PcOsSocketClose(sock);
    delete c;
    return 0;
}
}

void PcLobbyClientStart(unsigned int addr, unsigned short port, PcOsSocket sock, unsigned long long station,
                        const std::vector<unsigned char>& hello)
{
    Client* c = new Client;
    c->address = addr;
    c->port = port;
    c->stationId = station;
    c->initialSocket = sock;
    ParseLobbyHello(hello, &c->initialHello);
    c->stop = false;
    c->threadless = PcDebugMode();
    Lock();
    bool wanted = wantedAddress != 0 && wantedAddress == addr;
    if (wanted)
        wanted = std::find(wantedPorts.begin(), wantedPorts.end(), port) != wantedPorts.end();
    if (s_current != 0 || !wanted)
    {
        Unlock();
        PcOsSocketClose(sock);
        if (!wanted)
        {
            printf("[pc] lobby: not joining the session at %s (not the one connected to)\n",
                   FormatAddress(c).c_str());
            fflush(stdout);
        }
        delete c;
        return;
    }
    s_current = c;
    s_secret = 0;
    s_refusal.clear();
    ++s_hostedRevision;
    if (c->threadless)
    {
        s_refusal = L"debug mode (--debug) joins no online session";
        SetStateLocked(ePcLobby_Refused);
        Unlock();
        PcOsSocketClose(sock);
        printf("[pc] lobby: not joining the session at %s in debug mode\n", FormatAddress(c).c_str());
        fflush(stdout);
        return;
    }
    SetStateLocked(ePcLobby_Connecting);
    Unlock();
    C4JThreadImpl* t = new C4JThreadImpl(ThreadProc, c, "LobbyClient", 0);
    t->SetDeleteOnExit(true);
    t->Run();
}

bool PcLobbyClientRunning(unsigned int addr, unsigned short port)
{
    Lock();
    const bool running = s_current != 0 && s_current->address == addr && s_current->port == port;
    Unlock();
    return running;
}

void PcLobbyClientSetWanted(unsigned int addr, const std::vector<unsigned short>& ports)
{
    Lock();
    wantedAddress = addr;
    wantedPorts = ports;
    Unlock();
}

bool PcLobbyClientWanted(unsigned int addr, unsigned short port)
{
    Lock();
    const bool wanted = wantedAddress != 0 && wantedAddress == addr
                        && std::find(wantedPorts.begin(), wantedPorts.end(), port) != wantedPorts.end();
    Unlock();
    return wanted;
}

void PcLobbyClientStop()
{
    Lock();
    if (s_current != 0 && s_current->threadless)
        delete s_current;
    else if (s_current != 0)
        s_current->stop = true;
    s_current = 0;
    while (!s_relayed.empty())
    {
        PcOsSocketClose(s_relayed.front().socket);
        s_relayed.pop_front();
    }
    SetStateLocked(ePcLobby_Off);
    Unlock();
}

EPcLobbyState PcLobbyClientState()
{
    Lock();
    EPcLobbyState st = lobbyState;
    Unlock();
    return st;
}

void PcLobbyClientLinkCode(std::wstring* code, std::wstring* text)
{
    Lock();
    *code = s_linkCode;
    *text = s_linkText;
    Unlock();
}

unsigned int PcLobbyClientLceOnlineOffer()
{
    Lock();
    unsigned int n = lobbyState == ePcLobby_Linking && !lceBot.empty() ? lceOffers : 0;
    Unlock();
    return n;
}

void PcLobbyClientLinkLceOnline(const std::wstring& username)
{
    std::string name;
    for (size_t i = 0; i < username.size() && name.size() < 32; i++)
    {
        if (username[i] > 0x20 && username[i] < 0x7F)
            name += (char)username[i];
    }
    if (name.empty())
        return;
    Lock();
    lceName = name;
    lceNameWaiting = true;
    Unlock();
}

std::wstring PcLobbyClientRefusal()
{
    Lock();
    std::wstring r = s_refusal;
    Unlock();
    return r;
}

unsigned int PcLobbyClientRevision()
{
    Lock();
    unsigned int rev = s_revision;
    Unlock();
    return rev;
}

std::vector<PcLobbyWorld> PcLobbyClientWorlds(unsigned int* addr, unsigned short* port, unsigned long long* secret)
{
    Lock();
    std::vector<PcLobbyWorld> worlds = s_worlds;
    *addr = s_current != 0 ? s_current->address : 0;
    *port = s_current != 0 ? s_current->port : 0;
    *secret = s_secret;
    Unlock();
    return worlds;
}

std::vector<PcLobbyFriend> PcLobbyClientFriends(unsigned int* revision)
{
    Lock();
    std::vector<PcLobbyFriend> list = friends;
    *revision = friendsRevision;
    Unlock();
    return list;
}

void PcLobbyClientRemoveFriend(const std::string& id)
{
    if (id.empty())
        return;
    std::vector<unsigned char> f(1, kLobbyRemoveFriend);
    f.insert(f.end(), id.begin(), id.end());
    Lock();
    outgoing.push_back(f);
    Unlock();
}

std::vector<PcLobbyFriend> PcLobbyClientRequests(unsigned int* revision)
{
    Lock();
    std::vector<PcLobbyFriend> list = requests;
    *revision = requestsRevision;
    Unlock();
    return list;
}

void PcLobbyClientAnswerRequest(const std::string& id, bool accept)
{
    if (id.empty())
        return;
    std::vector<unsigned char> f(1, kLobbyAnswerRequest);
    f.push_back(accept ? 1 : 0);
    f.insert(f.end(), id.begin(), id.end());
    Lock();
    outgoing.push_back(f);
    Unlock();
}

void PcLobbyClientSendFriendRequest(const unsigned char uuid[16])
{
    std::vector<unsigned char> f(1, kLobbyFriendRequest);
    f.insert(f.end(), uuid, uuid + 16);
    Lock();
    outgoing.push_back(f);
    Unlock();
}

bool PcLobbyClientTakeNotice(std::wstring* text)
{
    Lock();
    bool had = hasNotice;
    *text = notice;
    hasNotice = false;
    Unlock();
    return had;
}

void PcLobbyClientSetHosted(const std::vector<unsigned char>& sessionData, unsigned char visibility)
{
    Lock();
    if (sessionData != s_hosted || visibility != s_hostedVisibility)
    {
        s_hosted = sessionData;
        s_hostedVisibility = visibility;
        ++s_hostedRevision;
    }
    Unlock();
}

bool PcLobbyClientTakeRelayed(PcOsSocket* socket, unsigned int* address, PcVerifiedIdentities* verified)
{
    Lock();
    const bool found = !s_relayed.empty();
    if (found)
    {
        *socket = s_relayed.front().socket;
        *address = s_relayed.front().address;
        *verified = s_relayed.front().verified;
        s_relayed.pop_front();
    }
    Unlock();
    if (found)
    {
        printf("[pc] join: a player is connecting through the lobby relay\n");
        fflush(stdout);
    }
    return found;
}

bool PcLobbyClientHasLeaderboards()
{
    Lock();
    bool has = s_current != 0 && lobbyState == ePcLobby_Connected && lobbyVersion >= kLobbyLeaderboardsVersion;
    Unlock();
    return has;
}

void PcLobbyClientPostScore(const unsigned char uuid[16], int board, unsigned int score, const unsigned int comment[10],
                            const std::wstring& name)
{
    std::vector<unsigned char> f(1, kLobbyPostScore);
    f.insert(f.end(), uuid, uuid + 16);
    PutU16(&f, (unsigned int)board);
    PutU32(&f, score);
    const unsigned char* bytes = (const unsigned char*)comment;
    f.insert(f.end(), bytes, bytes + kScoreCommentSize);
    std::string text = EncodeUtf8(name);
    if (text.size() > 255)
        text.resize(255);
    f.push_back((unsigned char)text.size());
    f.insert(f.end(), text.begin(), text.end());
    Lock();
    if (s_current != 0 && lobbyState == ePcLobby_Connected)
        outgoing.push_back(f);
    Unlock();
}

unsigned int PcLobbyClientAskScores(int kind, int board, unsigned int start, unsigned int count,
                                    const unsigned char uuid[16])
{
    unsigned int request = 0;
    Lock();
    if (s_current != 0 && lobbyState == ePcLobby_Connected)
    {
        request = scoresNext++;
        if (scoresNext == 0)
            scoresNext = 1;
        std::vector<unsigned char> f(1, kLobbyGetScores);
        PutU32(&f, request);
        f.push_back((unsigned char)kind);
        PutU16(&f, (unsigned int)board);
        PutU32(&f, start);
        PutU32(&f, count);
        f.insert(f.end(), uuid, uuid + 16);
        outgoing.push_back(f);
        scoresAsked = request;
        scoresResult = 0;
        scoresRows.clear();
        scoresTotal = 0;
    }
    Unlock();
    return request;
}

int PcLobbyClientTakeScores(unsigned int request, std::vector<PcLobbyScore>* rows, unsigned int* total)
{
    Lock();
    int result = -1;
    if (request != 0 && request == scoresAsked)
        result = scoresResult;
    if (result == 1)
    {
        rows->swap(scoresRows);
        *total = scoresTotal;
        scoresAsked = 0;
    }
    else if (result == -1 && request == scoresAsked)
    {
        scoresAsked = 0;
    }
    Unlock();
    return result;
}
