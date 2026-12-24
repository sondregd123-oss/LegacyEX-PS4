#include "platform/pc/PcDedicated.hpp"

#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/ConsoleUIController.hpp"
#include "game/network/CGameNetworkManager.hpp"
#include "game/network/INetworkPlayer.hpp"
#include "game/server/MinecraftServer.hpp"
#include "game/server/ServerPlayer.hpp"
#include "game/core/Difficulty.hpp"
#include "game/core/GameSessionData.hpp"
#include "game/core/GameType.hpp"
#include "game/network/PlayerInfoPacket.hpp"
#include "game/network/ServerGamePacketListenerImpl.hpp"
#include "game/world/generation/PlayerList.hpp"
#include "platform/pc/PcCommandParser.hpp"
#include "platform/pc/PcCommands.hpp"
#include "platform/pc/PcNetworkSession.hpp"
#include "platform/pc/PcOs.hpp"
#include "platform/wiiu/C4JStorage.hpp"
#include "platform/wiiu/C4JThreadImpl.hpp"
#include "platform/wiiu/CProfile.hpp"

#include "platform/pc/PcPaths.hpp"

#include <signal.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <wctype.h>

#include <map>
#include <string>

extern C_4JProfile* gProfile;
extern C4JStorage* gStorage;

namespace
{
const unsigned long long MINUTE_NS = 60ULL * 1000000000ULL;

const unsigned long long STOP_CHECK_NS = 1000000000ULL;
const char STOP_FILE[] = "/stop-server";
const char OPS_FILE[] = "/ops.txt";

bool s_dedicated = false;
bool phantomsOn = true;
int maxPlayers = GameSessionData::MAX_HUMAN_PLAYERS;
int saveMinutes = 15;
unsigned long long nextSaveTime = 0;
volatile sig_atomic_t stopSignalled = 0;
bool stopPending = false;
unsigned long long nextStopCheck = 0;
volatile sig_atomic_t saveNow = 0;
bool autoSaveOn = true;
bool savePending = false;
C4JThreadImpl* consoleThread = 0;

bool SameText(const std::wstring& a, const std::wstring& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (towlower(a[i]) != towlower(b[i]))
            return false;
    return true;
}

int ConsoleThreadProc(void*)
{
    char buf[512];
    while (fgets(buf, sizeof(buf), stdin) != 0)
    {
        char* cmd = buf;
        while (*cmd == ' ' || *cmd == '\t' || *cmd == '/')
            ++cmd;
        size_t len = strlen(cmd);
        while (len > 0 && (cmd[len - 1] == '\n' || cmd[len - 1] == '\r' || cmd[len - 1] == ' '))
            cmd[--len] = 0;
        if (len == 0)
            continue;
        if (strcmp(cmd, "stop") == 0)
        {
            printf("[pc] server: Stopping the server\n");
            fflush(stdout);
            stopSignalled = 1;
        }
        else
            PcCommandsQueueConsole(cmd);
    }
    return 0;
}

std::string OperatorsPath()
{
    return PcSaveRoot() + OPS_FILE;
}

bool ParseUuid(const char* s, std::string* out)
{
    while (*s == ' ' || *s == '\t')
        ++s;
    if (strncmp(s, "uuid=", 5) == 0)
        s += 5;
    std::string hex;
    for (; *s != 0 && *s != '#'; ++s)
    {
        const char c = *s;
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))
            hex += c;
        else if (c >= 'A' && c <= 'F')
            hex += (char)(c - 'A' + 'a');
        else if (c != '-' && c != ' ' && c != '\t' && c != '\r' && c != '\n')
            return false;
    }
    if (hex.size() != 32)
        return false;
    *out = hex;
    return true;
}

std::string FormatUuid(const unsigned char uuid[16])
{
    char buf[33];
    for (int i = 0; i < 16; ++i)
        snprintf(buf + i * 2, 3, "%02x", uuid[i]);
    return std::string(buf, 32);
}

std::map<std::string, std::wstring> ReadOperators()
{
    std::map<std::string, std::wstring> ops;
    FILE* fp = fopen(OperatorsPath().c_str(), "r");
    if (fp == 0)
        return ops;
    char buf[256];
    while (fgets(buf, sizeof(buf), fp) != 0)
    {
        std::string uuid;
        if (!ParseUuid(buf, &uuid))
            continue;
        std::string name;
        const char* hash = strchr(buf, '#');
        if (hash != 0)
        {
            name = hash + 1;
            while (!name.empty() && (name[0] == ' ' || name[0] == '\t'))
                name.erase(0, 1);
            while (!name.empty() && (name[name.size() - 1] == '\n' || name[name.size() - 1] == '\r'
                                     || name[name.size() - 1] == ' '))
                name.erase(name.size() - 1);
        }
        ops[uuid] = PcCommand::WidenUtf8(name);
    }
    fclose(fp);
    return ops;
}

bool WriteOperators(const std::map<std::string, std::wstring>& ops)
{
    const std::string path = OperatorsPath();
    const std::string tmpPath = path + ".tmp";
    FILE* fp = fopen(tmpPath.c_str(), "w");
    if (fp == 0)
        return false;
    fprintf(fp, "# Identity uuids with host privileges on this server, one per line.\n");
    for (std::map<std::string, std::wstring>::const_iterator it = ops.begin(); it != ops.end(); ++it)
    {
        if (it->second.empty())
            fprintf(fp, "%s\n", it->first.c_str());
        else
            fprintf(fp, "%s # %s\n", it->first.c_str(), PcCommand::NarrowUtf8(it->second).c_str());
    }
    const bool ok = fclose(fp) == 0;
    return ok && PcOsReplaceFile(tmpPath.c_str(), path.c_str());
}

bool PlayerUuid(boost::shared_ptr<ServerPlayer> player, std::string* uuid)
{
    if (player->mConnection == 0)
        return false;
    INetworkPlayer* networkPlayer = player->mConnection->getNetworkPlayer();
    unsigned char bytes[16];
    if (networkPlayer == 0 || networkPlayer->IsHost()
        || !PcNetworkSession::VerifiedUuid(networkPlayer->GetSmallId(), bytes))
        return false;
    *uuid = FormatUuid(bytes);
    return true;
}

void SetOperatorPrivileges(boost::shared_ptr<ServerPlayer> p, bool on)
{
    if (on)
    {
        p->enableAllPlayerPrivileges(true);
        p->setPlayerGamePrivilege(Player::ePlayerGamePrivilege_Moderator, 1);
    }
    else
    {
        p->setPlayerGamePrivilege(Player::ePlayerGamePrivilege_Moderator, 0);
        p->setPlayerGamePrivilege(Player::ePlayerGamePrivilege_Invisible, 0);
        p->setPlayerGamePrivilege(Player::ePlayerGamePrivilege_Invulnerable, 0);
        p->setPlayerGamePrivilege(Player::ePlayerGamePrivilege_CanFly, 0);
        p->setPlayerGamePrivilege(Player::ePlayerGamePrivilege_ExhaustionDisabled, 0);
        p->enableAllPlayerPrivileges(false);
    }
    gMinecraftServer->getPlayers()->broadcastAll(boost::shared_ptr<Packet>(new PlayerInfoPacket(p)));
}

void StopRequested()
{
    stopSignalled = 1;
}

void HideHostPlayer()
{
    if (gMinecraftServer == 0 || gMinecraftServer->getPlayers() == 0)
        return;
    std::vector<boost::shared_ptr<ServerPlayer> >* all = gMinecraftServer->getPlayers()->getPlayers();
    for (size_t i = 0; i < all->size(); ++i)
    {
        boost::shared_ptr<ServerPlayer> p = all->at(i);
        if (p->mHiddenHost && !p->isSpectator())
        {
            p->setGameMode(GameType::SPECTATOR);
            printf("[pc] server: %ls is the hidden host (spectator at spawn)\n", p->getName().c_str());
            fflush(stdout);
        }
    }
}
}

bool PcIsServerOperator(INetworkPlayer* player)
{
    unsigned char bytes[16];
    if (!s_dedicated || player == 0 || player->IsHost()
        || !PcNetworkSession::VerifiedUuid(player->GetSmallId(), bytes))
        return false;
    std::map<std::string, std::wstring> operators = ReadOperators();
    return operators.find(FormatUuid(bytes)) != operators.end();
}

bool PcPhantomsEnabled()
{
    return phantomsOn;
}

void PcSetPhantomsEnabled(bool on)
{
    phantomsOn = on;
}

int PcMaxPlayers()
{
    return maxPlayers;
}

void PcSetMaxPlayers(int players)
{
    if (players < 1)
        players = 1;
    if (players > GameSessionData::MAX_HUMAN_PLAYERS)
        players = GameSessionData::MAX_HUMAN_PLAYERS;
    maxPlayers = players;
}

bool PcIsHiddenHost(INetworkPlayer* player)
{
    return player != 0 && player->IsHost() && (s_dedicated || PcNetworkSession::JoinedDedicatedServer());
}

bool PcIsDedicatedServer()
{
    return s_dedicated;
}

void PcSetDedicatedServer(bool on)
{
    s_dedicated = on;
    if (!on)
        return;
    PcOsInstallStopHandler(StopRequested);
    if (consoleThread == 0)
    {
        consoleThread = new C4JThreadImpl(ConsoleThreadProc, 0, "ServerConsole", 0);
        consoleThread->Run();
    }
}

void PcSetDedicatedSaveMinutes(int minutes)
{
    saveMinutes = minutes < 1 ? 1 : minutes;
}

bool PcDedicatedStopRequested()
{
    if (!s_dedicated)
        return false;
    if (stopPending)
        return true;
    const unsigned long long now = PcOsMonotonicNanoseconds();
    bool stop = stopSignalled != 0;
    if (!stop && now >= nextStopCheck)
    {
        nextStopCheck = now + STOP_CHECK_NS;
        const std::string path = PcSaveRoot() + STOP_FILE;
        if (FILE* fp = fopen(path.c_str(), "r"))
        {
            fclose(fp);
            remove(path.c_str());
            stop = true;
        }
    }
    if (stop)
    {
        stopPending = true;
        printf("[pc] server: stop requested; saving the world and shutting down\n");
        fflush(stdout);
    }
    return stop;
}

void PcDedicatedTick()
{
    if (!s_dedicated)
        return;
    const unsigned long long now = PcOsMonotonicNanoseconds();
    if (!CGameNetworkManager::sInstance.IsInGameplay() || !CGameNetworkManager::sInstance.IsHost())
    {
        nextSaveTime = now + (unsigned long long)saveMinutes * MINUTE_NS;
        return;
    }
    HideHostPlayer();
    const int pad = gProfile->GetPrimaryPad();
    const bool idle =
        gApp.GetXuiAction(pad) == eXuiAction_Idle && gStorage->GetSaveState() == C4JStorage::ESaveGame_Idle;
    if (savePending && idle)
    {
        savePending = false;
        PcCommandsSaveFinished();
    }
    const bool manual = saveNow != 0;
    saveNow = 0;
    if (!manual && (now < nextSaveTime || !autoSaveOn))
    {
        if (now >= nextSaveTime)
            nextSaveTime = now + (unsigned long long)saveMinutes * MINUTE_NS;
        return;
    }
    if (!idle)
    {
        if (manual)
            saveNow = 1;
        return;
    }
    nextSaveTime = now + (unsigned long long)saveMinutes * MINUTE_NS;
    if (manual)
        printf("[pc] server: saving the world\n");
    else
        printf("[pc] server: saving the world (then every %d minutes)\n", saveMinutes);
    fflush(stdout);
    savePending = manual;
    gApp.SetAction(pad, eXuiAction_AutoSave, 0);
}

void PcDedicatedRequestStop()
{
    stopSignalled = 1;
}

void PcDedicatedRequestSave()
{
    saveNow = 1;
}

bool PcDedicatedAutoSaveEnabled()
{
    return autoSaveOn;
}

void PcDedicatedSetAutoSave(bool on)
{
    autoSaveOn = on;
}

bool PcServerPlayerUuid(const boost::shared_ptr<ServerPlayer>& player, std::string* uuid)
{
    return player && PlayerUuid(player, uuid);
}

bool PcOperatorListed(const std::string& uuid)
{
    std::map<std::string, std::wstring> ops = ReadOperators();
    return ops.find(uuid) != ops.end();
}

bool PcSetOperatorListed(const std::string& uuid, const std::wstring& name, bool listed)
{
    std::map<std::string, std::wstring> ops = ReadOperators();
    if (listed)
        ops[uuid] = name;
    else
        ops.erase(uuid);
    return WriteOperators(ops);
}

bool PcFindListedOperator(const std::wstring& name, std::string* uuid, std::wstring* listedName)
{
    std::map<std::string, std::wstring> ops = ReadOperators();
    for (std::map<std::string, std::wstring>::const_iterator it = ops.begin(); it != ops.end(); ++it)
    {
        if (!it->second.empty() && SameText(it->second, name))
        {
            *uuid = it->first;
            *listedName = it->second;
            return true;
        }
    }
    return false;
}

void PcApplyOperatorPrivileges(const boost::shared_ptr<ServerPlayer>& player, bool on)
{
    if (player)
        SetOperatorPrivileges(player, on);
}
