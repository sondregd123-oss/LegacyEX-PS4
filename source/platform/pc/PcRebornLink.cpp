#include "platform/pc/PcRebornLink.hpp"

#include "game/core/CriticalSection.hpp"
#include "game/core/GameSessionData.hpp"
#include "game/network/DisconnectPacket.hpp"
#include "game/world/generation/PlayerUID.hpp"
#include "platform/wiiu/NQRNetworkManager.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace
{
const unsigned char SESSION_JOIN_FAILED = 252;
const unsigned char SESSION_LEAVE = 253;
const unsigned char SESSION_JOIN = 254;
const unsigned char SESSION_ROOM_SYNC = 255;
const unsigned char LAST_PLAYER_CHANNEL = 3;

const unsigned int REBORN_PROTOCOL = 3;
const unsigned int REBORN_SESSION_VERSION = 0x881;
const int REBORN_SESSION_PLAYERS = 8;
const unsigned int REBORN_MAX_TEXT = 256;

struct JoinData
{
    unsigned int playerMask;
    PlayerUID playerUIDs[4];
    char onlineIds[4][21];
    char16_t displayNames[4][11];
};
static_assert(sizeof(JoinData) == 256, "has to match PcNetworkSession::ClientJoinData");

int rebornPort = 0;
std::vector<unsigned long long> stations;
OSFastMutex stationLock;
bool stationLockMade = false;

void LockStations()
{
    if (!stationLockMade)
    {
        InitializeCriticalSection(&stationLock);
        stationLockMade = true;
    }
    EnterCriticalSection(&stationLock);
}

void PutU8(std::vector<unsigned char>* out, unsigned int value)
{
    out->push_back(static_cast<unsigned char>(value));
}

void PutU16(std::vector<unsigned char>* out, unsigned int value)
{
    out->push_back(static_cast<unsigned char>(value >> 8));
    out->push_back(static_cast<unsigned char>(value));
}

void PutU32(std::vector<unsigned char>* out, unsigned int value)
{
    PutU16(out, value >> 16);
    PutU16(out, value & 0xffff);
}

void PutText(std::vector<unsigned char>* out, const std::wstring& text)
{
    PutU16(out, static_cast<unsigned int>(text.size()));
    for (size_t index = 0; index < text.size(); ++index)
        PutU16(out, static_cast<unsigned int>(text[index]) & 0xffff);
}

void PutUid(std::vector<unsigned char>* out, const PlayerUID& uid)
{
    if ((uid.flags & PlayerUID::FlagUuid) != 0)
    {
        out->insert(out->end(), uid.uuid.data, uid.uuid.data + 16);
    }
    else
    {
        out->insert(out->end(), uid.mii.createId, uid.mii.createId + 10);
        PutU16(out, 0);
        PutU32(out, uid.mii.principalId);
    }
    PutU32(out, uid.flags);
}

struct Reader
{
    const unsigned char* data;
    size_t size;
    size_t at;
    bool ok;
};

unsigned int GetU8(Reader* reader)
{
    if (!reader->ok || reader->at + 1 > reader->size)
    {
        reader->ok = false;
        return 0;
    }
    return reader->data[reader->at++];
}

unsigned int GetU16(Reader* reader)
{
    const unsigned int high = GetU8(reader);
    return (high << 8) | GetU8(reader);
}

unsigned int GetU32(Reader* reader)
{
    const unsigned int high = GetU16(reader);
    return (high << 16) | GetU16(reader);
}

std::wstring GetText(Reader* reader)
{
    std::wstring text;
    const unsigned int length = GetU16(reader);
    if (length > REBORN_MAX_TEXT)
        reader->ok = false;
    for (unsigned int index = 0; index < length && reader->ok; ++index)
        text.push_back(static_cast<wchar_t>(GetU16(reader)));
    return text;
}

PlayerUID GetUid(Reader* reader)
{
    unsigned char body[16];
    for (int index = 0; index < 16; ++index)
        body[index] = static_cast<unsigned char>(GetU8(reader));
    PlayerUID uid(0);
    uid.flags = GetU32(reader);
    if ((uid.flags & PlayerUID::FlagUuid) != 0)
    {
        std::memcpy(uid.uuid.data, body, 16);
    }
    else
    {
        std::memcpy(uid.mii.createId, body, 10);
        uid.mii.principalId = (static_cast<unsigned int>(body[12]) << 24) | (static_cast<unsigned int>(body[13]) << 16)
                              | (static_cast<unsigned int>(body[14]) << 8) | body[15];
    }
    return uid;
}

unsigned int SystemIdOf(unsigned long long station, unsigned long long localStation)
{
    if (station == localStation)
        return 0;
    const unsigned int id = static_cast<unsigned int>(station ^ (station >> 32)) & 0x7fffffff;
    return id != 0 ? id : 1;
}

unsigned int EmptyDetailsHash()
{
    unsigned int hash = 2166136261u;
    hash = (hash ^ 0x1f) * 16777619u;
    return hash;
}
}

void PcRebornSetPort(int port)
{
    rebornPort = port;
}

int PcRebornPort()
{
    return rebornPort;
}

void PcRebornAddStation(unsigned long long stationId)
{
    LockStations();
    stations.push_back(stationId);
    LeaveCriticalSection(&stationLock);
}

void PcRebornRemoveStation(unsigned long long stationId)
{
    LockStations();
    for (size_t index = 0; index < stations.size(); ++index)
    {
        if (stations[index] == stationId)
        {
            stations.erase(stations.begin() + index);
            break;
        }
    }
    LeaveCriticalSection(&stationLock);
}

bool PcRebornIsStation(unsigned long long stationId)
{
    if (rebornPort == 0)
        return false;
    bool found = false;
    LockStations();
    for (size_t index = 0; index < stations.size(); ++index)
    {
        if (stations[index] == stationId)
            found = true;
    }
    LeaveCriticalSection(&stationLock);
    return found;
}

bool PcRebornHasStations()
{
    if (rebornPort == 0)
        return false;
    LockStations();
    const bool any = !stations.empty();
    LeaveCriticalSection(&stationLock);
    return any;
}

void PcRebornAddFrame(unsigned char channel, unsigned char flags, const unsigned char* payload, size_t size,
                      std::vector<unsigned char>* out)
{
    out->push_back(channel);
    out->push_back(flags);
    PutU32(out, static_cast<unsigned int>(size));
    if (size != 0)
        out->insert(out->end(), payload, payload + size);
}

bool PcRebornSessionInfo(const std::vector<unsigned char>& sessionData, unsigned short port,
                         std::vector<unsigned char>* frames)
{
    if (sessionData.size() < sizeof(GameSessionData))
        return false;
    GameSessionData data;
    std::memcpy(static_cast<void*>(&data), &sessionData[0], sizeof(GameSessionData));

    std::vector<unsigned char> body;
    PutU16(&body, REBORN_PROTOCOL);
    PutU16(&body, port);
    PutU32(&body, 1);
    std::wstring hostName;
    for (int index = 0; index < GameSessionData::MAX_GAMERTAG_LENGTH && data.m_hostGamertag.m_name[index] != 0; ++index)
        hostName.push_back(static_cast<wchar_t>(static_cast<unsigned char>(data.m_hostGamertag.m_name[index])));
    PutText(&body, hostName);
    PutU16(&body, REBORN_SESSION_VERSION);
    body.insert(body.end(), data.m_hostGamertag.m_name, data.m_hostGamertag.m_name + GameSessionData::MAX_GAMERTAG_LENGTH);
    for (int index = 0; index < REBORN_SESSION_PLAYERS; ++index)
        body.insert(body.end(), data.m_playerGamertags[index].m_name,
                    data.m_playerGamertags[index].m_name + GameSessionData::MAX_GAMERTAG_LENGTH);
    PutU32(&body, data.m_gameHostOptions);
    PutU32(&body, data.m_texturePackParentId);
    PutU8(&body, data.m_subTexturePackId);
    PutU8(&body, data.m_bPublicGame ? 1 : 0);
    PutU8(&body, data.m_numPlayers);
    PutU8(&body, data.m_bGameStarted ? 1 : 0);
    PutU8(&body, data.m_gameModeId);
    PutU8(&body, data.m_miniGameId);
    PutU32(&body, data.m_customGameModeHostOptions);
    PutU8(&body, REBORN_SESSION_PLAYERS);
    PutU8(&body, data.m_pcDedicated != 0 ? 1 : 0);
    PutU32(&body, EmptyDetailsHash());
    PutU8(&body, 1);
    PutText(&body, std::wstring());
    PutU16(&body, 0);
    PcRebornAddFrame(kPcRebornChannelSessionInfo, 0, &body[0], body.size(), frames);
    return true;
}

bool PcRebornIncoming(unsigned char channel, unsigned char flags, const unsigned char* payload, size_t size,
                      std::vector<unsigned char>* message)
{
    message->clear();
    if (channel <= LAST_PLAYER_CHANNEL)
    {
        message->push_back(channel);
        message->push_back(flags);
        if (size != 0)
            message->insert(message->end(), payload, payload + size);
        return true;
    }

    Reader reader;
    reader.data = payload;
    reader.size = size;
    reader.at = 0;
    reader.ok = true;

    if (channel == kPcRebornChannelJoin)
    {
        const unsigned int protocol = GetU16(&reader);
        const unsigned int version = GetU16(&reader);
        JoinData join;
        std::memset(static_cast<void*>(&join), 0, sizeof(join));
        join.playerMask = GetU8(&reader) & 0xf;
        for (int user = 0; user < 4; ++user)
        {
            if ((join.playerMask & (1u << user)) == 0)
                continue;
            join.playerUIDs[user] = GetUid(&reader);
            const std::wstring onlineName = GetText(&reader);
            const std::wstring displayName = GetText(&reader);
            for (size_t index = 0; index < 20 && index < onlineName.size(); ++index)
                join.onlineIds[user][index] = static_cast<char>(onlineName[index] < 128 ? onlineName[index] : '?');
            for (size_t index = 0; index < 10 && index < displayName.size(); ++index)
                join.displayNames[user][index] = static_cast<char16_t>(displayName[index]);
        }
        if (!reader.ok || protocol != REBORN_PROTOCOL || version != REBORN_SESSION_VERSION)
        {
            printf("[pc] reborn: a join could not be read (protocol %u, version 0x%x)\n", protocol, version);
            fflush(stdout);
            return false;
        }
        message->push_back(SESSION_JOIN);
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&join);
        message->insert(message->end(), bytes, bytes + sizeof(join));
        return true;
    }
    if (channel == kPcRebornChannelLeave)
    {
        const unsigned int mask = GetU8(&reader) & 0xf;
        if (!reader.ok)
            return false;
        message->push_back(SESSION_LEAVE);
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&mask);
        message->insert(message->end(), bytes, bytes + sizeof(mask));
        return true;
    }
    return true;
}

void PcRebornOutgoing(unsigned long long localStation, unsigned long long peerStation, const unsigned char* data,
                      unsigned int size, std::vector<unsigned char>* frames)
{
    if (size == 0)
        return;
    const unsigned char channel = data[0];
    if (channel <= LAST_PLAYER_CHANNEL)
    {
        if (size >= 2)
            PcRebornAddFrame(channel, data[1], data + 2, size - 2, frames);
        return;
    }
    if (channel == SESSION_ROOM_SYNC)
    {
        const size_t slotSize = sizeof(NQRNetworkManager::PlayerSyncData);
        const unsigned int slots = static_cast<unsigned int>((size - 1) / slotSize);
        if (slots == 0)
            return;
        std::vector<NQRNetworkManager::PlayerSyncData> players(slots);
        std::memcpy(static_cast<void*>(&players[0]), data + 1, slots * slotSize);
        unsigned int count = players[0].m_uiPlayerCountMinusOne + 1;
        if (count > slots)
            count = slots;

        std::vector<unsigned char> body;
        PutU32(&body, SystemIdOf(peerStation, localStation));
        PutU8(&body, count);
        for (unsigned int index = 0; index < count; ++index)
        {
            const NQRNetworkManager::PlayerSyncData& player = players[index];
            PutU32(&body, SystemIdOf(player.m_uiStationId, localStation));
            PutU8(&body, player.m_uiLocalPlayerIndex);
            PutU8(&body, player.m_uiSmallId);
            PutUid(&body, player);
            std::wstring onlineName;
            for (int at = 0; at < 22 && player.m_szNetworkName[at] != 0; ++at)
                onlineName.push_back(static_cast<wchar_t>(static_cast<unsigned char>(player.m_szNetworkName[at])));
            std::wstring displayName;
            for (int at = 0; at < 11 && player.m_szMiiName[at] != 0; ++at)
                displayName.push_back(static_cast<wchar_t>(player.m_szMiiName[at]));
            PutText(&body, onlineName);
            PutText(&body, displayName);
        }
        PcRebornAddFrame(kPcRebornChannelRoomSync, 0, &body[0], body.size(), frames);
        return;
    }
    if (channel == SESSION_JOIN_FAILED && size == 1 + 2 * sizeof(unsigned int))
    {
        unsigned int failed[2];
        std::memcpy(failed, data + 1, sizeof(failed));
        unsigned int reason = DisconnectPacket::eDisconnectReason_CannotJoinGame;
        if (failed[1] == 0)
            reason = DisconnectPacket::eDisconnectReason_GameFull;
        else if (failed[1] == 1)
            reason = DisconnectPacket::eDisconnectReason_MiiInUse;
        unsigned char body[2];
        body[0] = static_cast<unsigned char>(failed[0]);
        body[1] = static_cast<unsigned char>(reason);
        PcRebornAddFrame(kPcRebornChannelJoinFailed, 0, body, 2, frames);
        return;
    }
}
