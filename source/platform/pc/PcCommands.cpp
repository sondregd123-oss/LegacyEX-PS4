#include "platform/pc/PcCommands.hpp"

#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/Difficulty.hpp"
#include "game/core/GameType.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/core/L10N.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/network/ClientboundChatPacket.hpp"
#include "game/network/ClientboundSetSpawnPositionPacket.hpp"
#include "game/network/CGameNetworkManager.hpp"
#include "game/network/DisconnectPacket.hpp"
#include "game/network/INetworkPlayer.hpp"
#include "game/network/ServerGamePacketListenerImpl.hpp"
#include "game/network/ServerSettingsChangedPacket.hpp"
#include "game/server/MinecraftServer.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/server/ServerPlayer.hpp"
#include "game/server/ServerPlayerGameMode.hpp"
#include "game/ui/AbstractContainerMenu.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/PlayerList.hpp"
#include "platform/pc/PcBanList.hpp"
#include "platform/pc/PcCommandParser.hpp"
#include "platform/pc/PcDedicated.hpp"
#include "platform/pc/PcNetworkSession.hpp"
#include "platform/pc/PcScripts.hpp"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <vector>

#include <boost/pointer_cast.hpp>

using namespace PcCommand;

namespace
{
const wchar_t kColorRed[] = L"§c";
const wchar_t kColorGray[] = L"§7";
const wchar_t kConsoleName[] = L"Server";

const wchar_t kContextHere[] = L"<--[HERE]";
const wchar_t kRequiresPlayer[] = L"A player is required to run this command here";
const wchar_t kRequiresEntity[] = L"An entity is required to run this command here";
const wchar_t kUnknownPlayer[] = L"That player does not exist";
const wchar_t kNoPlayerFound[] = L"No player was found";

const wchar_t kAdminMessage[] = L"[%s: %s]";
const wchar_t kEmote[] = L"* %s %s";
const wchar_t kAnnouncement[] = L"[%s] %s";
const wchar_t kWhisperIncoming[] = L"%s whispers to you: %s";
const wchar_t kWhisperOutgoing[] = L"You whisper to %s: %s";
const wchar_t kListPlayers[] = L"There are %s of a max %s players online: %s";
const wchar_t kHelpFailed[] = L"Unknown command or insufficient permissions";

const wchar_t kKickSuccess[] = L"Kicked %s: %s";
const wchar_t kKickDefaultReason[] = L"Kicked by an operator";
const wchar_t kBanSuccess[] = L"Banned %s: %s";
const wchar_t kBanFailed[] = L"Nothing changed. The player is already banned";
const wchar_t kBanDefaultReason[] = L"Banned by an operator.";
const wchar_t kPardonSuccess[] = L"Unbanned %s";
const wchar_t kPardonFailed[] = L"Nothing changed. The player isn't banned";
const wchar_t kBanListNone[] = L"There are no bans";
const wchar_t kBanListList[] = L"There are %s bans:";
const wchar_t kBanListEntry[] = L"%s was banned by %s: %s";
const wchar_t kOpSuccess[] = L"Made %s a server operator";
const wchar_t kOpFailed[] = L"Nothing changed. The player already is an operator";
const wchar_t kDeopSuccess[] = L"Made %s no longer a server operator";
const wchar_t kDeopFailed[] = L"Nothing changed. The player is not an operator";

const wchar_t kGameModeSelf[] = L"Set own game mode to %s";
const wchar_t kGameModeOther[] = L"Set %s's game mode to %s";
const wchar_t kGameModeChanged[] = L"Your game mode has been updated to %s";
const wchar_t kTeleportEntitySingle[] = L"Teleported %s to %s";
const wchar_t kTeleportEntityMultiple[] = L"Teleported %s entities to %s";
const wchar_t kTeleportLocationSingle[] = L"Teleported %s to %s, %s, %s";
const wchar_t kTeleportLocationMultiple[] = L"Teleported %s entities to %s, %s, %s";
const wchar_t kTeleportNotSameDimension[] = L"Unable to teleport because players are not in the same dimension";
const wchar_t kTimeSet[] = L"Set the time to %s";
const wchar_t kTimeQuery[] = L"The time is %s";
const wchar_t kWeatherClear[] = L"Set the weather to clear";
const wchar_t kWeatherRain[] = L"Set the weather to rain";
const wchar_t kWeatherThunder[] = L"Set the weather to rain & thunder";
const wchar_t kDifficultySuccess[] = L"The difficulty has been set to %s";
const wchar_t kDifficultyQuery[] = L"The difficulty is %s";
const wchar_t kDifficultyFailure[] = L"The difficulty did not change; it is already set to %s";
const wchar_t kKillSingle[] = L"Killed %s";
const wchar_t kKillMultiple[] = L"Killed %s entities";
const wchar_t kGiveSingle[] = L"Gave %s %s to %s";
const wchar_t kGiveMultiple[] = L"Gave %s %s to %s players";
const wchar_t kGiveTooMany[] = L"Can't give more than %s of %s";
const wchar_t kClearSingle[] = L"Removed %s items from player %s";
const wchar_t kClearMultiple[] = L"Removed %s items from %s players";
const wchar_t kClearTestSingle[] = L"Found %s matching items on player %s";
const wchar_t kClearTestMultiple[] = L"Found %s matching items on %s players";
const wchar_t kClearFailedSingle[] = L"No items were found on player %s";
const wchar_t kClearFailedMultiple[] = L"No items were found on %s players";
const wchar_t kExperienceAddPointsSingle[] = L"Gave %s experience points to %s";
const wchar_t kExperienceAddPointsMultiple[] = L"Gave %s experience points to %s players";
const wchar_t kExperienceAddLevelsSingle[] = L"Gave %s experience levels to %s";
const wchar_t kExperienceAddLevelsMultiple[] = L"Gave %s experience levels to %s players";
const wchar_t kExperienceSetPointsSingle[] = L"Set %s experience points on %s";
const wchar_t kExperienceSetPointsMultiple[] = L"Set %s experience points on %s players";
const wchar_t kExperienceSetLevelsSingle[] = L"Set %s experience levels on %s";
const wchar_t kExperienceSetLevelsMultiple[] = L"Set %s experience levels on %s players";
const wchar_t kExperienceSetPointsInvalid[] =
    L"Cannot set experience points above the maximum points for the player's current level";
const wchar_t kExperienceQueryPoints[] = L"%s has %s experience points";
const wchar_t kExperienceQueryLevels[] = L"%s has %s experience levels";
const wchar_t kGameRuleQuery[] = L"Gamerule %s is currently set to: %s";
const wchar_t kGameRuleSet[] = L"Gamerule %s is now set to: %s";
const wchar_t kSeed[] = L"Seed: %s";
const wchar_t kSpawnPointSingle[] = L"Set spawn point to %s, %s, %s for %s";
const wchar_t kSpawnPointMultiple[] = L"Set spawn point to %s, %s, %s for %s players";
const wchar_t kSetWorldSpawn[] = L"Set the world spawn point to %s, %s, %s";
const wchar_t kStopping[] = L"Stopping the server";
const wchar_t kSaving[] = L"Saving the game (this may take a moment!)";
const wchar_t kSaved[] = L"Saved the game";
const wchar_t kSaveDisabled[] = L"Automatic saving is now disabled";
const wchar_t kSaveEnabled[] = L"Automatic saving is now enabled";
const wchar_t kSaveAlreadyOff[] = L"Saving is already turned off";
const wchar_t kSaveAlreadyOn[] = L"Saving is already turned on";

const int kTicksPerDay = 24000;
const int kDefaultWeatherTicks = 6000;
const int kMaxWeatherSeconds = 1000000;
const int kMaxGiveStacks = 100;

const int kLevelEveryone = 0;
const int kLevelGameMaster = 2;
const int kLevelModerator = 3;
const int kLevelOwner = 4;

struct GameRuleOption
{
    const wchar_t* name;
    eGameHostOption option;
};

const eGameHostOption kSwordBlockingRule = eGameHostOption_All;

const GameRuleOption kGameRules[] = {
    {L"doDaylightCycle", eGameHostOption_DoDaylightCycle},
    {L"doFireTick", eGameHostOption_FireSpreads},
    {L"doMobLoot", eGameHostOption_DoMobLoot},
    {L"doMobSpawning", eGameHostOption_DoMobSpawning},
    {L"doTileDrops", eGameHostOption_DoTileDrops},
    {L"doWeatherCycle", eGameHostOption_DoWeatherCycle},
    {L"keepInventory", eGameHostOption_KeepInventory},
    {L"mobGriefing", eGameHostOption_MobGriefing},
    {L"naturalRegeneration", eGameHostOption_NaturalRegeneration},
    {L"swordBlocking", kSwordBlockingRule},
};

std::unique_ptr<PcCommand::CommandDispatcher> s_dispatcher;
std::mutex s_consoleLock;
std::vector<std::string> s_consoleLines;
std::atomic<bool> s_saveFinished(false);
std::vector<CommandSource> s_saveRequesters;

bool IsMiniGame()
{
    return gApp.GetGameHostOption(eGameHostOption_MiniGame) != 0;
}

bool CheatsAllowed(const CommandSource& source)
{
    if (IsMiniGame())
        return false;
    return source.console || gApp.GetGameHostOption(eGameHostOption_CheatsEnabled) != 0;
}

Requirement RequireLevel(int level)
{
    return [level](const CommandSource& source) {
        return source.permissionLevel >= level;
    };
}

Requirement RequireCheats()
{
    return [](const CommandSource& source) {
        return source.permissionLevel >= kLevelGameMaster && CheatsAllowed(source);
    };
}

Requirement RequireGameMaster()
{
    return [](const CommandSource& source) {
        return source.permissionLevel >= kLevelGameMaster && !IsMiniGame();
    };
}

Requirement RequireDedicated()
{
    return [](const CommandSource& source) {
        return source.permissionLevel >= kLevelOwner && PcIsDedicatedServer();
    };
}

INetworkPlayer* NetworkPlayerOf(const boost::shared_ptr<ServerPlayer>& player)
{
    if (!player || !player->mConnection)
        return NULL;
    return player->mConnection->getNetworkPlayer();
}

int PermissionLevelOf(const boost::shared_ptr<ServerPlayer>& player)
{
    if (!player || player->mHiddenHost)
        return kLevelEveryone;
    INetworkPlayer* networkPlayer = NetworkPlayerOf(player);
    if (networkPlayer != NULL && networkPlayer->IsHost())
        return kLevelOwner;
    if (player->isModerator())
        return kLevelModerator;
    return kLevelEveryone;
}

std::wstring StripColors(const std::wstring& text)
{
    std::wstring result;
    for (size_t index = 0; index < text.size(); ++index)
    {
        if (text[index] == 0xA7 && index + 1 < text.size())
        {
            ++index;
            continue;
        }
        result += text[index];
    }
    return result;
}

void ConsolePrint(const std::wstring& text)
{
    printf("[pc] server: %s\n", NarrowUtf8(StripColors(text)).c_str());
    fflush(stdout);
}

void SendToPlayer(const boost::shared_ptr<ServerPlayer>& player, const std::wstring& text)
{
    if (!player || !player->mConnection)
        return;
    player->mConnection->send(
        boost::shared_ptr<Packet>(new ClientboundChatPacket(text, ClientboundChatPacket::eChatPacketMessage_Text, -1)));
}

void SendToSource(const CommandSource& source, const std::wstring& text)
{
    if (source.console)
        ConsolePrint(text);
    else
        SendToPlayer(source.player, text);
}

std::vector<boost::shared_ptr<ServerPlayer> > OnlinePlayers()
{
    std::vector<boost::shared_ptr<ServerPlayer> > result;
    if (gMinecraftServer == NULL || gMinecraftServer->getPlayers() == NULL)
        return result;
    std::vector<boost::shared_ptr<ServerPlayer> >* players = gMinecraftServer->getPlayers()->getPlayers();
    for (size_t index = 0; index < players->size(); ++index)
        if (players->at(index) && !players->at(index)->mHiddenHost)
            result.push_back(players->at(index));
    return result;
}

void Broadcast(const std::wstring& text)
{
    std::vector<boost::shared_ptr<ServerPlayer> > players = OnlinePlayers();
    for (size_t index = 0; index < players.size(); ++index)
        SendToPlayer(players[index], text);
    if (PcIsDedicatedServer())
        ConsolePrint(text);
}

void SendSuccess(const CommandSource& source, const std::wstring& message, bool broadcastToOps)
{
    SendToSource(source, message);
    if (!broadcastToOps)
        return;
    const std::wstring admin = kColorGray + Translate(kAdminMessage, source.name, message);
    std::vector<boost::shared_ptr<ServerPlayer> > players = OnlinePlayers();
    for (size_t index = 0; index < players.size(); ++index)
        if (players[index] != source.player && PermissionLevelOf(players[index]) >= kLevelModerator)
            SendToPlayer(players[index], admin);
    if (!source.console && PcIsDedicatedServer())
        ConsolePrint(admin);
}

void SendFailure(const CommandSource& source, const CommandError& error)
{
    SendToSource(source, kColorRed + error.message);
    if (!error.hasContext || error.cursor < 0)
        return;
    const int length = static_cast<int>(error.input.size());
    const int cursor = error.cursor < length ? error.cursor : length;
    std::wstring context = kColorGray;
    if (cursor > 10)
        context += L"...";
    const int start = cursor - 10 > 0 ? cursor - 10 : 0;
    context += error.input.substr(static_cast<size_t>(start), static_cast<size_t>(cursor - start));
    context += kColorRed;
    if (cursor < length)
        context += error.input.substr(static_cast<size_t>(cursor));
    context += kContextHere;
    SendToSource(source, context);
}

CommandSource MakeConsoleSource()
{
    CommandSource source;
    source.name = kConsoleName;
    source.permissionLevel = kLevelOwner;
    source.console = true;
    source.position.x = 0.0;
    source.position.y = 0.0;
    source.position.z = 0.0;
    source.yRotation = 0.0f;
    source.xRotation = 0.0f;
    source.dimension = 0;
    if (gMinecraftServer != NULL && gMinecraftServer->getLevel(0) != NULL)
    {
        const BlockPos spawn = gMinecraftServer->getLevel(0)->getSharedSpawnPos();
        source.position.x = spawn.x;
        source.position.y = spawn.y;
        source.position.z = spawn.z;
    }
    return source;
}

CommandSource MakePlayerSource(const boost::shared_ptr<ServerPlayer>& player)
{
    CommandSource source;
    source.player = player;
    source.name = player->getName();
    source.permissionLevel = PermissionLevelOf(player);
    source.console = false;
    source.position.x = player->mX;
    source.position.y = player->mY;
    source.position.z = player->mZ;
    source.yRotation = player->mYRot;
    source.xRotation = player->mXRot;
    source.dimension = player->mDimension;
    return source;
}

bool RequirePlayer(const CommandSource& source, CommandError* error)
{
    if (!source.player)
    {
        *error = MakeError(kRequiresPlayer);
        return false;
    }
    return true;
}

std::wstring EntityName(const boost::shared_ptr<Entity>& entity)
{
    boost::shared_ptr<ServerPlayer> player = boost::dynamic_pointer_cast<ServerPlayer>(entity);
    if (player)
        return player->getName();
    const std::wstring custom = entity->getName();
    if (!custom.empty())
        return custom;
    const int displayId = EntityIO::getNameDisplayId(entity->getEncodeId());
    if (displayId >= 0)
        return L10N::GetString(displayId);
    return EntityIO::getTranslationName(entity);
}

std::wstring GameModeName(int mode)
{
    switch (mode)
    {
    case 1:
        return L"Creative Mode";
    case 2:
        return L"Adventure Mode";
    case 3:
        return L"Spectator Mode";
    default:
        return L"Survival Mode";
    }
}

std::wstring DifficultyName(int difficulty)
{
    static const wchar_t* const kNames[] = {L"Peaceful", L"Easy", L"Normal", L"Hard"};
    return kNames[difficulty & 3];
}

std::string FormatUuid(const unsigned char uuid[16])
{
    static const char kDigits[] = "0123456789abcdef";
    std::string text;
    for (int index = 0; index < 16; ++index)
    {
        text += kDigits[uuid[index] >> 4];
        text += kDigits[uuid[index] & 15];
    }
    return text;
}

bool VerifiedUuidOf(const boost::shared_ptr<ServerPlayer>& player, std::string* uuid)
{
    INetworkPlayer* networkPlayer = NetworkPlayerOf(player);
    unsigned char bytes[16];
    if (networkPlayer == NULL || networkPlayer->IsLocal()
        || !PcNetworkSession::VerifiedUuid(networkPlayer->GetSmallId(), bytes))
        return false;
    *uuid = FormatUuid(bytes);
    return true;
}

std::wstring DashedUuid(const std::string& uuid)
{
    std::wstring text = WidenAscii(uuid);
    if (text.size() == 32)
    {
        text.insert(20, 1, L'-');
        text.insert(16, 1, L'-');
        text.insert(12, 1, L'-');
        text.insert(8, 1, L'-');
    }
    return text;
}

struct Profile
{
    std::wstring name;
    std::string uuid;
    boost::shared_ptr<ServerPlayer> online;
};

bool SameName(const std::wstring& first, const std::wstring& second)
{
    if (first.size() != second.size())
        return false;
    for (size_t index = 0; index < first.size(); ++index)
    {
        wchar_t a = first[index];
        wchar_t b = second[index];
        if (a >= L'A' && a <= L'Z')
            a = static_cast<wchar_t>(a + 32);
        if (b >= L'A' && b <= L'Z')
            b = static_cast<wchar_t>(b + 32);
        if (a != b)
            return false;
    }
    return true;
}

bool ResolveProfiles(const CommandContext& context, const std::wstring& name, std::vector<Profile>* profiles,
                     CommandError* error)
{
    profiles->clear();
    const ParsedArgument& argument = context.getArgument(name);
    if (argument.text.empty())
    {
        std::vector<boost::shared_ptr<ServerPlayer> > players;
        if (!argument.selector.findPlayers(context.getSource(), &players, error))
            return false;
        if (players.empty())
        {
            *error = MakeError(kNoPlayerFound);
            return false;
        }
        for (size_t index = 0; index < players.size(); ++index)
        {
            Profile profile;
            profile.name = players[index]->getName();
            profile.online = players[index];
            VerifiedUuidOf(players[index], &profile.uuid);
            profiles->push_back(profile);
        }
        return true;
    }
    Profile profile;
    std::vector<boost::shared_ptr<ServerPlayer> > players = OnlinePlayers();
    for (size_t index = 0; index < players.size() && !profile.online; ++index)
    {
        if (SameName(players[index]->getName(), argument.text))
        {
            profile.name = players[index]->getName();
            profile.online = players[index];
            VerifiedUuidOf(players[index], &profile.uuid);
        }
    }
    if (!profile.online)
    {
        const std::vector<PcBanEntry> bans = PcBanListRead();
        for (size_t index = 0; index < bans.size() && profile.uuid.empty(); ++index)
        {
            if (SameName(bans[index].name, argument.text))
            {
                profile.name = bans[index].name;
                profile.uuid = bans[index].uuid;
            }
        }
    }
    if (!profile.online && profile.uuid.empty() && PcIsDedicatedServer())
        PcFindListedOperator(argument.text, &profile.uuid, &profile.name);
    if (!profile.online && profile.uuid.empty())
    {
        *error = MakeError(kUnknownPlayer);
        return false;
    }
    profiles->push_back(profile);
    return true;
}

void Disconnect(const boost::shared_ptr<ServerPlayer>& player, DisconnectPacket::eDisconnectReason reason)
{
    INetworkPlayer* networkPlayer = NetworkPlayerOf(player);
    if (networkPlayer == NULL || networkPlayer->IsLocal())
        return;
    player->mConnection->pcKick(reason);
}

void BroadcastHostOptions()
{
    gMinecraftServer->getPlayers()->broadcastAll(
        boost::shared_ptr<Packet>(new ServerSettingsChangedPacket(1, gApp.GetGameHostOption(eGameHostOption_All))));
    CGameNetworkManager::sInstance.UpdateAndSetGameSessionData(0);
}

void ResyncInventory(const boost::shared_ptr<ServerPlayer>& player)
{
    if (player->mInventoryMenu != NULL)
        player->mInventoryMenu->broadcastChanges();
    if (player->mContainerMenu != NULL && player->mContainerMenu != player->mInventoryMenu)
        player->mContainerMenu->broadcastChanges();
}

void GiveExperiencePoints(const boost::shared_ptr<ServerPlayer>& player, int amount)
{
    player->mExperienceProgress += static_cast<float>(amount) / static_cast<float>(player->getXpNeededForNextLevel());
    long long total = static_cast<long long>(player->mTotalExperience) + amount;
    if (total < 0)
        total = 0;
    if (total > INT_MAX)
        total = INT_MAX;
    player->mTotalExperience = static_cast<int>(total);
    while (player->mExperienceProgress < 0.0f)
    {
        const float points = player->mExperienceProgress * static_cast<float>(player->getXpNeededForNextLevel());
        if (player->mExperienceLevel > 0)
        {
            player->giveExperienceLevels(-1);
            player->mExperienceProgress = 1.0f + points / static_cast<float>(player->getXpNeededForNextLevel());
        }
        else
        {
            player->giveExperienceLevels(-1);
            player->mExperienceProgress = 0.0f;
        }
    }
    while (player->mExperienceProgress >= 1.0f)
    {
        player->mExperienceProgress = (player->mExperienceProgress - 1.0f)
                                      * static_cast<float>(player->getXpNeededForNextLevel());
        player->giveExperienceLevels(1);
        player->mExperienceProgress /= static_cast<float>(player->getXpNeededForNextLevel());
    }
    player->mLastSentTotalExperience = -1;
}

void TeleportEntity(const boost::shared_ptr<Entity>& entity, double x, double y, double z, float yRotation,
                    float xRotation)
{
    boost::shared_ptr<ServerPlayer> player = boost::dynamic_pointer_cast<ServerPlayer>(entity);
    if (player)
    {
        if (player->isSleeping())
            player->stopSleepInBed(true, true, false);
        player->stopRidingBeforeTeleport();
        player->mConnection->teleport(x, y, z, yRotation, xRotation, true, true);
        return;
    }
    entity->moveTo(x, y, z, yRotation, xRotation);
}

int DimensionOf(const boost::shared_ptr<Entity>& entity)
{
    return entity->mDimension;
}

bool ExecuteHelpAll(CommandContext& context, CommandError*)
{
    const CommandSource& source = context.getSource();
    std::map<std::wstring, std::wstring> lines;
    const std::vector<std::pair<CommandNode*, std::wstring> > usages = s_dispatcher->getSmartUsage(
        s_dispatcher->getRoot(), source);
    for (size_t index = 0; index < usages.size(); ++index)
        lines[usages[index].first->getName()] = L"/" + usages[index].second;
    if (source.player)
    {
        std::map<std::string, std::string> scripts;
        PcScriptsHostCommandList(&scripts);
        for (std::map<std::string, std::string>::const_iterator it = scripts.begin(); it != scripts.end(); ++it)
        {
            const std::wstring name = WidenUtf8(it->first);
            if (lines.find(name) == lines.end())
                lines[name] = L"/" + name + (it->second.empty() ? L"" : L" - " + WidenUtf8(it->second));
        }
    }
    for (std::map<std::wstring, std::wstring>::const_iterator it = lines.begin(); it != lines.end(); ++it)
        SendSuccess(source, it->second, false);
    return true;
}

bool ExecuteHelpCommand(CommandContext& context, CommandError* error)
{
    const CommandSource& source = context.getSource();
    const std::wstring command = context.getArgument(L"command").text;
    const ParseResults parse = s_dispatcher->parse(command, source);
    if (parse.nodes.empty())
    {
        *error = MakeError(kHelpFailed);
        return false;
    }
    const std::vector<std::pair<CommandNode*, std::wstring> > usages = s_dispatcher->getSmartUsage(parse.nodes.back(),
                                                                                                   source);
    for (size_t index = 0; index < usages.size(); ++index)
        SendSuccess(source, L"/" + command + L" " + usages[index].second, false);
    return true;
}

bool ExecuteList(CommandContext& context, bool showUuids)
{
    std::vector<boost::shared_ptr<ServerPlayer> > players = OnlinePlayers();
    std::wstring names;
    for (size_t index = 0; index < players.size(); ++index)
    {
        if (index > 0)
            names += L", ";
        names += players[index]->getName();
        std::string uuid;
        if (showUuids && VerifiedUuidOf(players[index], &uuid))
            names += L" (" + DashedUuid(uuid) + L")";
    }
    int maxPlayers = static_cast<int>(CGameNetworkManager::sInstance.GetMaxPlayers());
    if (PcIsDedicatedServer() && maxPlayers > 1)
        --maxPlayers;
    SendSuccess(
        context.getSource(),
        Translate(kListPlayers, IntegerText(static_cast<long long>(players.size())), IntegerText(maxPlayers), names),
        false);
    return true;
}

bool ExecuteMe(CommandContext& context, CommandError*)
{
    Broadcast(Translate(kEmote, context.getSource().name, context.getMessage(L"action")));
    return true;
}

bool ExecuteMessage(CommandContext& context, CommandError* error)
{
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (!context.getPlayers(L"targets", &targets, error))
        return false;
    const CommandSource& source = context.getSource();
    const std::wstring message = context.getMessage(L"message");
    for (size_t index = 0; index < targets.size(); ++index)
    {
        SendToPlayer(targets[index], kColorGray + Translate(kWhisperIncoming, source.name, message));
        SendSuccess(source, kColorGray + Translate(kWhisperOutgoing, targets[index]->getName(), message), false);
    }
    return true;
}

bool ExecuteSay(CommandContext& context, CommandError*)
{
    Broadcast(Translate(kAnnouncement, context.getSource().name, context.getMessage(L"message")));
    return true;
}

bool ExecuteKick(CommandContext& context, CommandError* error)
{
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (!context.getPlayers(L"targets", &targets, error))
        return false;
    const std::wstring reason = context.hasArgument(L"reason") ? context.getMessage(L"reason") : kKickDefaultReason;
    for (size_t index = 0; index < targets.size(); ++index)
    {
        Disconnect(targets[index], DisconnectPacket::eDisconnectReason_Kicked);
        SendSuccess(context.getSource(), Translate(kKickSuccess, targets[index]->getName(), reason), true);
    }
    return true;
}

bool ExecuteBan(CommandContext& context, CommandError* error)
{
    std::vector<Profile> profiles;
    if (!ResolveProfiles(context, L"targets", &profiles, error))
        return false;
    const std::wstring reason = context.hasArgument(L"reason") ? context.getMessage(L"reason") : kBanDefaultReason;
    std::vector<PcBanEntry> bans = PcBanListRead();
    int banned = 0;
    for (size_t index = 0; index < profiles.size(); ++index)
    {
        const Profile& profile = profiles[index];
        if (profile.uuid.empty() || PcBanListContains(profile.uuid))
            continue;
        PcBanEntry entry;
        entry.uuid = profile.uuid;
        entry.name = profile.name;
        entry.source = context.getSource().name;
        entry.reason = reason;
        bans.push_back(entry);
        PcBanListWrite(bans);
        ++banned;
        SendSuccess(context.getSource(), Translate(kBanSuccess, profile.name, reason), true);
        if (profile.online)
            Disconnect(profile.online, DisconnectPacket::eDisconnectReason_BannedByHost);
    }
    if (banned == 0)
    {
        *error = MakeError(kBanFailed);
        return false;
    }
    return true;
}

bool ExecutePardon(CommandContext& context, CommandError* error)
{
    std::vector<Profile> profiles;
    if (!ResolveProfiles(context, L"targets", &profiles, error))
        return false;
    std::vector<PcBanEntry> bans = PcBanListRead();
    int pardoned = 0;
    for (size_t index = 0; index < profiles.size(); ++index)
    {
        for (size_t entry = 0; entry < bans.size(); ++entry)
        {
            if (!profiles[index].uuid.empty() && bans[entry].uuid == profiles[index].uuid)
            {
                bans.erase(bans.begin() + static_cast<long>(entry));
                PcBanListWrite(bans);
                ++pardoned;
                SendSuccess(context.getSource(), Translate(kPardonSuccess, profiles[index].name), true);
                break;
            }
        }
    }
    if (pardoned == 0)
    {
        *error = MakeError(kPardonFailed);
        return false;
    }
    return true;
}

bool ExecuteBanList(CommandContext& context, bool players)
{
    const CommandSource& source = context.getSource();
    const std::vector<PcBanEntry> bans = players ? PcBanListRead() : std::vector<PcBanEntry>();
    if (bans.empty())
    {
        SendSuccess(source, kBanListNone, false);
        return true;
    }
    SendSuccess(source, Translate(kBanListList, IntegerText(static_cast<long long>(bans.size()))), false);
    for (size_t index = 0; index < bans.size(); ++index)
        SendSuccess(source, Translate(kBanListEntry, bans[index].name, bans[index].source, bans[index].reason), false);
    return true;
}

bool IsOperator(const Profile& profile)
{
    if (profile.online && PermissionLevelOf(profile.online) >= kLevelModerator)
        return true;
    return PcIsDedicatedServer() && !profile.uuid.empty() && PcOperatorListed(profile.uuid);
}

bool ExecuteOperator(CommandContext& context, CommandError* error, bool makeOperator)
{
    std::vector<Profile> profiles;
    if (!ResolveProfiles(context, L"targets", &profiles, error))
        return false;
    int changed = 0;
    for (size_t index = 0; index < profiles.size(); ++index)
    {
        const Profile& profile = profiles[index];
        if (IsOperator(profile) == makeOperator)
            continue;
        INetworkPlayer* networkPlayer = NetworkPlayerOf(profile.online);
        if (networkPlayer != NULL && networkPlayer->IsHost())
            continue;
        if (PcIsDedicatedServer())
        {
            if (profile.uuid.empty() || !PcSetOperatorListed(profile.uuid, profile.name, makeOperator))
                continue;
        }
        else if (!profile.online)
            continue;
        if (profile.online)
            PcApplyOperatorPrivileges(profile.online, makeOperator);
        ++changed;
        SendSuccess(context.getSource(), Translate(makeOperator ? kOpSuccess : kDeopSuccess, profile.name), true);
    }
    if (changed == 0)
    {
        *error = MakeError(makeOperator ? kOpFailed : kDeopFailed);
        return false;
    }
    return true;
}

bool ExecuteGameMode(CommandContext& context, CommandError* error, int mode)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (context.hasArgument(L"target"))
    {
        if (!context.getPlayers(L"target", &targets, error))
            return false;
    }
    else
    {
        if (!RequirePlayer(source, error))
            return false;
        targets.push_back(source.player);
    }
    for (size_t index = 0; index < targets.size(); ++index)
    {
        const boost::shared_ptr<ServerPlayer>& player = targets[index];
        const GameType* current = player->mGameMode != NULL ? player->mGameMode->GetGameType() : NULL;
        if (current != NULL && current->getId() == mode)
            continue;
        player->setGameMode(GameType::byId(mode));
        player->mFallDistance = 0.0f;
        if (player == source.player)
            SendSuccess(source, Translate(kGameModeSelf, GameModeName(mode)), true);
        else
        {
            SendToPlayer(player, Translate(kGameModeChanged, GameModeName(mode)));
            SendSuccess(source, Translate(kGameModeOther, player->getName(), GameModeName(mode)), true);
        }
    }
    return true;
}

bool ExecuteTeleportToEntity(CommandContext& context, CommandError* error, bool sourceIsTarget)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<Entity> > targets;
    if (sourceIsTarget)
    {
        if (!source.player)
        {
            *error = MakeError(kRequiresEntity);
            return false;
        }
        targets.push_back(source.player);
    }
    else if (!context.getEntities(L"targets", &targets, error))
        return false;
    boost::shared_ptr<Entity> destination;
    if (!context.getEntity(L"destination", &destination, error))
        return false;
    int moved = 0;
    for (size_t index = 0; index < targets.size(); ++index)
    {
        if (DimensionOf(targets[index]) != DimensionOf(destination))
            continue;
        TeleportEntity(targets[index], destination->mX, destination->mY, destination->mZ, destination->mYRot,
                       destination->mXRot);
        ++moved;
    }
    if (moved == 0)
    {
        *error = MakeError(kTeleportNotSameDimension);
        return false;
    }
    if (targets.size() == 1)
        SendSuccess(source, Translate(kTeleportEntitySingle, EntityName(targets[0]), EntityName(destination)), true);
    else
        SendSuccess(source,
                    Translate(kTeleportEntityMultiple, IntegerText(static_cast<long long>(targets.size())),
                              EntityName(destination)),
                    true);
    return true;
}

bool ExecuteTeleportToLocation(CommandContext& context, CommandError* error, bool sourceIsTarget)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<Entity> > targets;
    if (sourceIsTarget)
    {
        if (!source.player)
        {
            *error = MakeError(kRequiresEntity);
            return false;
        }
        targets.push_back(source.player);
    }
    else if (!context.getEntities(L"targets", &targets, error))
        return false;
    const Vec3d position = context.getArgument(L"location").coordinates.resolvePosition(source);
    const bool hasRotation = context.hasArgument(L"rotation");
    int moved = 0;
    for (size_t index = 0; index < targets.size(); ++index)
    {
        const boost::shared_ptr<Entity>& entity = targets[index];
        if (DimensionOf(entity) != source.dimension)
            continue;
        float yRotation = entity->mYRot;
        float xRotation = entity->mXRot;
        if (hasRotation)
            context.getArgument(L"rotation").coordinates.resolveRotation(source, &yRotation, &xRotation);
        TeleportEntity(entity, position.x, position.y, position.z, yRotation, xRotation);
        ++moved;
    }
    if (moved == 0)
    {
        *error = MakeError(kTeleportNotSameDimension);
        return false;
    }
    const std::wstring x = JavaDoubleText(position.x);
    const std::wstring y = JavaDoubleText(position.y);
    const std::wstring z = JavaDoubleText(position.z);
    if (targets.size() == 1)
        SendSuccess(source, Translate(kTeleportLocationSingle, EntityName(targets[0]), x, y, z), true);
    else
        SendSuccess(source,
                    Translate(kTeleportLocationMultiple, IntegerText(static_cast<long long>(targets.size())), x, y, z),
                    true);
    return true;
}

long long OverworldDayTime()
{
    return gMinecraftServer->getLevel(0)->getDayTime();
}

bool ExecuteTimeSet(CommandContext& context, int time)
{
    for (unsigned int index = 0; index < gMinecraftServer->mLevels.length; ++index)
        if (gMinecraftServer->mLevels[index] != NULL)
            gMinecraftServer->mLevels[index]->forceDayTime(time);
    SendSuccess(context.getSource(), Translate(kTimeSet, IntegerText(time)), true);
    return true;
}

bool ExecuteTimeAdd(CommandContext& context, int time)
{
    for (unsigned int index = 0; index < gMinecraftServer->mLevels.length; ++index)
    {
        ServerLevel* level = gMinecraftServer->mLevels[index];
        if (level != NULL)
            level->forceDayTime(level->getDayTime() + time);
    }
    SendSuccess(context.getSource(), Translate(kTimeSet, IntegerText(OverworldDayTime() % kTicksPerDay)), true);
    return true;
}

bool ExecuteTimeQuery(CommandContext& context, long long value)
{
    SendSuccess(context.getSource(), Translate(kTimeQuery, IntegerText(value)), false);
    return true;
}

bool ExecuteWeather(CommandContext& context, int kind)
{
    const int duration = context.hasArgument(L"duration") ? context.getArgument(L"duration").integer * 20
                                                          : kDefaultWeatherTicks;
    ServerLevel* level = gMinecraftServer->getLevel(0);
    LevelData* levelData = level->getLevelData();
    if (kind == 0)
    {
        levelData->setClearWeatherTime(duration);
        levelData->setRainTime(0);
        levelData->setThunderTime(0);
        levelData->setRaining(false);
        levelData->setThundering(false);
    }
    else
    {
        levelData->setClearWeatherTime(0);
        levelData->setRainTime(duration);
        levelData->setThunderTime(duration);
        levelData->setRaining(true);
        levelData->setThundering(kind == 2);
    }
    level->tickWeather(true);
    SendSuccess(context.getSource(), kind == 0 ? kWeatherClear : (kind == 1 ? kWeatherRain : kWeatherThunder), true);
    return true;
}

bool ExecuteDifficulty(CommandContext& context, CommandError* error, int difficulty)
{
    const int current = static_cast<int>(gApp.GetGameHostOption(eGameHostOption_Difficulty) & 3);
    if (difficulty < 0)
    {
        SendSuccess(context.getSource(), Translate(kDifficultyQuery, DifficultyName(current)), false);
        return true;
    }
    if (difficulty == current)
    {
        *error = MakeError(Translate(kDifficultyFailure, DifficultyName(difficulty)));
        return false;
    }
    gMinecraftServer->setDifficulty(Difficulty::byId(difficulty));
    SendSuccess(context.getSource(), Translate(kDifficultySuccess, DifficultyName(difficulty)), true);
    return true;
}

bool ExecuteKill(CommandContext& context, CommandError* error)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<Entity> > targets;
    if (context.hasArgument(L"targets"))
    {
        if (!context.getEntities(L"targets", &targets, error))
            return false;
    }
    else
    {
        if (!source.player)
        {
            *error = MakeError(kRequiresEntity);
            return false;
        }
        targets.push_back(source.player);
    }
    for (size_t index = 0; index < targets.size(); ++index)
        targets[index]->kill();
    if (targets.size() == 1)
        SendSuccess(source, Translate(kKillSingle, EntityName(targets[0])), true);
    else
        SendSuccess(source, Translate(kKillMultiple, IntegerText(static_cast<long long>(targets.size()))), true);
    return true;
}

bool ExecuteGive(CommandContext& context, CommandError* error)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (!context.getPlayers(L"targets", &targets, error))
        return false;
    Item* item = Item::byString(context.getArgument(L"item").text);
    const int count = context.hasArgument(L"count") ? context.getArgument(L"count").integer : 1;
    const int maxStack = item->getMaxStackSize() > 0 ? item->getMaxStackSize() : 1;
    not_null_ptr<ItemInstance> display(new ItemInstance(item, count));
    const std::wstring displayName = L"[" + display->getHoverName() + L"]";
    if (count > maxStack * kMaxGiveStacks)
    {
        *error = MakeError(Translate(kGiveTooMany, IntegerText(maxStack * kMaxGiveStacks), displayName));
        return false;
    }
    for (size_t index = 0; index < targets.size(); ++index)
    {
        const boost::shared_ptr<ServerPlayer>& player = targets[index];
        int remaining = count;
        while (remaining > 0)
        {
            const int stackSize = remaining < maxStack ? remaining : maxStack;
            remaining -= stackSize;
            not_null_ptr<ItemInstance> stack(new ItemInstance(item, stackSize));
            player->mInventory->add(stack);
            if (!stack->isEmpty())
                player->drop(stack, false);
        }
        ResyncInventory(player);
    }
    if (targets.size() == 1)
        SendSuccess(source, Translate(kGiveSingle, IntegerText(count), displayName, targets[0]->getName()), true);
    else
        SendSuccess(source,
                    Translate(kGiveMultiple, IntegerText(count), displayName,
                              IntegerText(static_cast<long long>(targets.size()))),
                    true);
    return true;
}

bool ExecuteClear(CommandContext& context, CommandError* error)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (context.hasArgument(L"targets"))
    {
        if (!context.getPlayers(L"targets", &targets, error))
            return false;
    }
    else
    {
        if (!RequirePlayer(source, error))
            return false;
        targets.push_back(source.player);
    }
    Item* item = context.hasArgument(L"item") ? Item::byString(context.getArgument(L"item").text) : NULL;
    const int maxCount = context.hasArgument(L"maxCount") ? context.getArgument(L"maxCount").integer : -1;
    long long total = 0;
    for (size_t index = 0; index < targets.size(); ++index)
    {
        total += targets[index]->mInventory->clearInventory(item, -1, maxCount, NULL);
        ResyncInventory(targets[index]);
    }
    const std::wstring count = IntegerText(static_cast<long long>(targets.size()));
    if (total == 0)
    {
        *error = MakeError(targets.size() == 1 ? Translate(kClearFailedSingle, targets[0]->getName())
                                               : Translate(kClearFailedMultiple, count));
        return false;
    }
    if (maxCount == 0)
        SendSuccess(source,
                    targets.size() == 1 ? Translate(kClearTestSingle, IntegerText(total), targets[0]->getName())
                                        : Translate(kClearTestMultiple, IntegerText(total), count),
                    true);
    else
        SendSuccess(source,
                    targets.size() == 1 ? Translate(kClearSingle, IntegerText(total), targets[0]->getName())
                                        : Translate(kClearMultiple, IntegerText(total), count),
                    true);
    return true;
}

bool ExecuteExperienceAdd(CommandContext& context, CommandError* error, bool levels)
{
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (!context.getPlayers(L"targets", &targets, error))
        return false;
    const int amount = context.getArgument(L"amount").integer;
    for (size_t index = 0; index < targets.size(); ++index)
    {
        if (levels)
        {
            targets[index]->giveExperienceLevels(amount);
            targets[index]->mLastSentTotalExperience = -1;
        }
        else
            GiveExperiencePoints(targets[index], amount);
    }
    const std::wstring amountText = IntegerText(amount);
    if (targets.size() == 1)
        SendSuccess(context.getSource(),
                    Translate(levels ? kExperienceAddLevelsSingle : kExperienceAddPointsSingle, amountText,
                              targets[0]->getName()),
                    true);
    else
        SendSuccess(context.getSource(),
                    Translate(levels ? kExperienceAddLevelsMultiple : kExperienceAddPointsMultiple, amountText,
                              IntegerText(static_cast<long long>(targets.size()))),
                    true);
    return true;
}

bool ExecuteExperienceSet(CommandContext& context, CommandError* error, bool levels)
{
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (!context.getPlayers(L"targets", &targets, error))
        return false;
    const int amount = context.getArgument(L"amount").integer;
    int changed = 0;
    for (size_t index = 0; index < targets.size(); ++index)
    {
        const boost::shared_ptr<ServerPlayer>& player = targets[index];
        if (levels)
            player->mExperienceLevel = amount;
        else
        {
            if (amount >= player->getXpNeededForNextLevel())
                continue;
            player->mExperienceProgress = static_cast<float>(amount)
                                          / static_cast<float>(player->getXpNeededForNextLevel());
        }
        player->mLastSentTotalExperience = -1;
        ++changed;
    }
    if (changed == 0)
    {
        *error = MakeError(kExperienceSetPointsInvalid);
        return false;
    }
    const std::wstring amountText = IntegerText(amount);
    if (targets.size() == 1)
        SendSuccess(context.getSource(),
                    Translate(levels ? kExperienceSetLevelsSingle : kExperienceSetPointsSingle, amountText,
                              targets[0]->getName()),
                    true);
    else
        SendSuccess(context.getSource(),
                    Translate(levels ? kExperienceSetLevelsMultiple : kExperienceSetPointsMultiple, amountText,
                              IntegerText(static_cast<long long>(targets.size()))),
                    true);
    return true;
}

bool ExecuteExperienceQuery(CommandContext& context, CommandError* error, bool levels)
{
    boost::shared_ptr<ServerPlayer> player;
    if (!context.getPlayer(L"targets", &player, error))
        return false;
    const long long value = levels ? player->mExperienceLevel
                                   : static_cast<long long>(std::floor(
                                         player->mExperienceProgress * player->getXpNeededForNextLevel() + 0.5f));
    SendSuccess(
        context.getSource(),
        Translate(levels ? kExperienceQueryLevels : kExperienceQueryPoints, player->getName(), IntegerText(value)),
        false);
    return true;
}

bool ExecuteGameRuleQuery(CommandContext& context, const GameRuleOption& rule)
{
    const bool value = rule.option == kSwordBlockingRule ? gApp.GetSwordBlocking()
                                                         : gApp.GetGameHostOption(rule.option) != 0;
    SendSuccess(context.getSource(), Translate(kGameRuleQuery, rule.name, value ? L"true" : L"false"), false);
    return true;
}

bool ExecuteGameRuleSet(CommandContext& context, const GameRuleOption& rule)
{
    const bool value = context.getArgument(L"value").boolean;
    if (rule.option == kSwordBlockingRule)
    {
        gApp.SetSwordBlocking(value);
    }
    else
    {
        gApp.SetGameHostOption(rule.option, value ? 1 : 0);
        BroadcastHostOptions();
    }
    SendSuccess(context.getSource(), Translate(kGameRuleSet, rule.name, value ? L"true" : L"false"), true);
    return true;
}

bool ExecuteSeed(CommandContext& context, CommandError*)
{
    SendSuccess(context.getSource(), Translate(kSeed, IntegerText(gMinecraftServer->getLevel(0)->getSeed())), false);
    return true;
}

BlockPos ResolveBlockPos(const CommandContext& context, const std::wstring& name)
{
    const CommandSource& source = context.getSource();
    Vec3d position = source.position;
    if (context.hasArgument(name))
        position = context.getArgument(name).coordinates.resolvePosition(source);
    return BlockPos(static_cast<int>(std::floor(position.x)), static_cast<int>(std::floor(position.y)),
                    static_cast<int>(std::floor(position.z)));
}

bool ExecuteSpawnPoint(CommandContext& context, CommandError* error)
{
    const CommandSource& source = context.getSource();
    std::vector<boost::shared_ptr<ServerPlayer> > targets;
    if (context.hasArgument(L"targets"))
    {
        if (!context.getPlayers(L"targets", &targets, error))
            return false;
    }
    else
    {
        if (!RequirePlayer(source, error))
            return false;
        targets.push_back(source.player);
    }
    const BlockPos position = ResolveBlockPos(context, L"pos");
    for (size_t index = 0; index < targets.size(); ++index)
        targets[index]->setRespawnPosition(new BlockPos(position), true);
    const std::wstring x = IntegerText(position.x);
    const std::wstring y = IntegerText(position.y);
    const std::wstring z = IntegerText(position.z);
    std::vector<std::wstring> arguments;
    arguments.push_back(x);
    arguments.push_back(y);
    arguments.push_back(z);
    if (targets.size() == 1)
    {
        arguments.push_back(targets[0]->getName());
        SendSuccess(source, Translate(kSpawnPointSingle, arguments), true);
    }
    else
    {
        arguments.push_back(IntegerText(static_cast<long long>(targets.size())));
        SendSuccess(source, Translate(kSpawnPointMultiple, arguments), true);
    }
    return true;
}

bool ExecuteSetWorldSpawn(CommandContext& context, CommandError*)
{
    const BlockPos position = ResolveBlockPos(context, L"pos");
    gMinecraftServer->getLevel(0)->setSpawnPos(position);
    gMinecraftServer->getPlayers()->broadcastAll(boost::shared_ptr<ClientboundSetSpawnPositionPacket>(
        new ClientboundSetSpawnPositionPacket(position.x, position.y, position.z)));
    SendSuccess(context.getSource(),
                Translate(kSetWorldSpawn, IntegerText(position.x), IntegerText(position.y), IntegerText(position.z)),
                true);
    return true;
}

bool ExecuteStop(CommandContext& context, CommandError*)
{
    SendSuccess(context.getSource(), kStopping, true);
    PcDedicatedRequestStop();
    return true;
}

bool ExecuteSaveAll(CommandContext& context, CommandError*)
{
    SendSuccess(context.getSource(), kSaving, false);
    s_saveRequesters.push_back(context.getSource());
    PcDedicatedRequestSave();
    return true;
}

bool ExecuteSaveToggle(CommandContext& context, CommandError* error, bool enable)
{
    if (PcDedicatedAutoSaveEnabled() == enable)
    {
        *error = MakeError(enable ? kSaveAlreadyOn : kSaveAlreadyOff);
        return false;
    }
    PcDedicatedSetAutoSave(enable);
    SendSuccess(context.getSource(), enable ? kSaveEnabled : kSaveDisabled, true);
    return true;
}

bool ExecutePhantoms(CommandContext& context, int state)
{
    if (state >= 0)
        PcSetPhantomsEnabled(state != 0);
    SendSuccess(context.getSource(),
                state < 0 ? (PcPhantomsEnabled() ? L"Phantoms are on" : L"Phantoms are off")
                          : (state != 0 ? L"Phantoms now spawn until the server restarts"
                                        : L"Phantoms no longer spawn until the server restarts"),
                state >= 0);
    return true;
}

void RegisterCommands(PcCommand::CommandDispatcher& dispatcher)
{
    using std::placeholders::_1;
    using std::placeholders::_2;

    dispatcher.registerCommand(Literal(L"help")
                                   ->executes(ExecuteHelpAll)
                                   ->then(Argument(L"command", GreedyStringArgument())->executes(ExecuteHelpCommand)));
    dispatcher.registerCommand(Literal(L"list")
                                   ->executes([](CommandContext& context, CommandError*) {
                                       return ExecuteList(context, false);
                                   })
                                   ->then(Literal(L"uuids")->executes([](CommandContext& context, CommandError*) {
                                       return ExecuteList(context, true);
                                   })));
    dispatcher.registerCommand(Literal(L"me")->then(Argument(L"action", MessageArgument())->executes(ExecuteMe)));
    CommandNode* message = dispatcher.registerCommand(
        Literal(L"msg")->then(Argument(L"targets", EntityArgument(false, true))
                                  ->then(Argument(L"message", MessageArgument())->executes(ExecuteMessage))));
    dispatcher.registerCommand(Literal(L"tell")->redirect(message));
    dispatcher.registerCommand(Literal(L"w")->redirect(message));

    dispatcher.registerCommand(Literal(L"say")
                                   ->requires(RequireLevel(kLevelGameMaster))
                                   ->then(Argument(L"message", MessageArgument())->executes(ExecuteSay)));
    dispatcher.registerCommand(Literal(L"kick")
                                   ->requires(RequireLevel(kLevelModerator))
                                   ->then(Argument(L"targets", EntityArgument(false, true))
                                              ->executes(ExecuteKick)
                                              ->then(Argument(L"reason", MessageArgument())->executes(ExecuteKick))));
    dispatcher.registerCommand(Literal(L"ban")
                                   ->requires(RequireLevel(kLevelModerator))
                                   ->then(Argument(L"targets", GameProfileArgument())
                                              ->executes(ExecuteBan)
                                              ->then(Argument(L"reason", MessageArgument())->executes(ExecuteBan))));
    dispatcher.registerCommand(Literal(L"pardon")
                                   ->requires(RequireLevel(kLevelModerator))
                                   ->then(Argument(L"targets", GameProfileArgument())->executes(ExecutePardon)));
    dispatcher.registerCommand(Literal(L"banlist")
                                   ->requires(RequireLevel(kLevelModerator))
                                   ->executes([](CommandContext& context, CommandError*) {
                                       return ExecuteBanList(context, true);
                                   })
                                   ->then(Literal(L"ips")->executes([](CommandContext& context, CommandError*) {
                                       return ExecuteBanList(context, false);
                                   }))
                                   ->then(Literal(L"players")->executes([](CommandContext& context, CommandError*) {
                                       return ExecuteBanList(context, true);
                                   })));
    dispatcher.registerCommand(
        Literal(L"op")
            ->requires(RequireLevel(kLevelModerator))
            ->then(
                Argument(L"targets", GameProfileArgument())->executes([](CommandContext& context, CommandError* error) {
                    return ExecuteOperator(context, error, true);
                })));
    dispatcher.registerCommand(
        Literal(L"deop")
            ->requires(RequireLevel(kLevelModerator))
            ->then(
                Argument(L"targets", GameProfileArgument())->executes([](CommandContext& context, CommandError* error) {
                    return ExecuteOperator(context, error, false);
                })));

    CommandNode* gameMode = Literal(L"gamemode")->requires(RequireCheats());
    const wchar_t* const kModes[] = {L"survival", L"creative", L"adventure", L"spectator"};
    for (int mode = 0; mode < 4; ++mode)
    {
        CommandFunction run = [mode](CommandContext& context, CommandError* error) {
            return ExecuteGameMode(context, error, mode);
        };
        gameMode->then(Literal(kModes[mode])
                           ->executes(run)
                           ->then(Argument(L"target", EntityArgument(false, true))->executes(run)));
    }
    dispatcher.registerCommand(gameMode);

    CommandNode* teleport = dispatcher.registerCommand(
        Literal(L"teleport")
            ->requires(RequireCheats())
            ->then(Argument(L"location", Vec3Argument())->executes([](CommandContext& context, CommandError* error) {
                return ExecuteTeleportToLocation(context, error, true);
            }))
            ->then(Argument(L"destination", EntityArgument(true, false))
                       ->executes([](CommandContext& context, CommandError* error) {
                           return ExecuteTeleportToEntity(context, error, true);
                       }))
            ->then(Argument(L"targets", EntityArgument(false, false))
                       ->then(Argument(L"location", Vec3Argument())
                                  ->executes([](CommandContext& context, CommandError* error) {
                                      return ExecuteTeleportToLocation(context, error, false);
                                  })
                                  ->then(Argument(L"rotation", RotationArgument())
                                             ->executes([](CommandContext& context, CommandError* error) {
                                                 return ExecuteTeleportToLocation(context, error, false);
                                             })))
                       ->then(Argument(L"destination", EntityArgument(true, false))
                                  ->executes([](CommandContext& context, CommandError* error) {
                                      return ExecuteTeleportToEntity(context, error, false);
                                  }))));
    dispatcher.registerCommand(Literal(L"tp")->requires(RequireCheats())->redirect(teleport));

    CommandNode* timeSet = Literal(L"set");
    const wchar_t* const kTimeNames[] = {L"day", L"noon", L"night", L"midnight"};
    const int kTimeValues[] = {1000, 6000, 13000, 18000};
    for (int index = 0; index < 4; ++index)
    {
        const int value = kTimeValues[index];
        timeSet->then(Literal(kTimeNames[index])->executes([value](CommandContext& context, CommandError*) {
            return ExecuteTimeSet(context, value);
        }));
    }
    timeSet->then(Argument(L"time", TimeArgument())->executes([](CommandContext& context, CommandError*) {
        return ExecuteTimeSet(context, context.getArgument(L"time").integer);
    }));
    dispatcher.registerCommand(
        Literal(L"time")
            ->requires(RequireCheats())
            ->then(timeSet)
            ->then(Literal(L"add")->then(
                Argument(L"time", TimeArgument())->executes([](CommandContext& context, CommandError*) {
                    return ExecuteTimeAdd(context, context.getArgument(L"time").integer);
                })))
            ->then(Literal(L"query")
                       ->then(Literal(L"daytime")->executes([](CommandContext& context, CommandError*) {
                           return ExecuteTimeQuery(context, OverworldDayTime() % kTicksPerDay);
                       }))
                       ->then(Literal(L"gametime")->executes([](CommandContext& context, CommandError*) {
                           return ExecuteTimeQuery(context, gMinecraftServer->getLevel(0)->getGameTime() % INT_MAX);
                       }))
                       ->then(Literal(L"day")->executes([](CommandContext& context, CommandError*) {
                           return ExecuteTimeQuery(context, OverworldDayTime() / kTicksPerDay % INT_MAX);
                       }))));

    CommandNode* weather = Literal(L"weather")->requires(RequireCheats());
    const wchar_t* const kWeatherNames[] = {L"clear", L"rain", L"thunder"};
    for (int kind = 0; kind < 3; ++kind)
    {
        CommandFunction run = [kind](CommandContext& context, CommandError*) {
            return ExecuteWeather(context, kind);
        };
        weather->then(Literal(kWeatherNames[kind])
                          ->executes(run)
                          ->then(Argument(L"duration", IntegerArgument(0, kMaxWeatherSeconds))->executes(run)));
    }
    dispatcher.registerCommand(weather);

    CommandNode* difficulty = Literal(L"difficulty")
                                  ->requires(RequireGameMaster())
                                  ->executes([](CommandContext& context, CommandError* error) {
                                      return ExecuteDifficulty(context, error, -1);
                                  });
    const wchar_t* const kDifficulties[] = {L"peaceful", L"easy", L"normal", L"hard"};
    for (int level = 0; level < 4; ++level)
        difficulty->then(Literal(kDifficulties[level])->executes([level](CommandContext& context, CommandError* error) {
            return ExecuteDifficulty(context, error, level);
        }));
    dispatcher.registerCommand(difficulty);

    dispatcher.registerCommand(Literal(L"kill")
                                   ->requires(RequireCheats())
                                   ->executes(ExecuteKill)
                                   ->then(Argument(L"targets", EntityArgument(false, false))->executes(ExecuteKill)));
    dispatcher.registerCommand(
        Literal(L"give")
            ->requires(RequireCheats())
            ->then(Argument(L"targets", EntityArgument(false, true))
                       ->then(Argument(L"item", ItemArgument())
                                  ->executes(ExecuteGive)
                                  ->then(Argument(L"count", IntegerArgument(1, INT_MAX))->executes(ExecuteGive)))));
    dispatcher.registerCommand(
        Literal(L"clear")
            ->requires(RequireCheats())
            ->executes(ExecuteClear)
            ->then(Argument(L"targets", EntityArgument(false, true))
                       ->executes(ExecuteClear)
                       ->then(Argument(L"item", ItemArgument())
                                  ->executes(ExecuteClear)
                                  ->then(Argument(L"maxCount", IntegerArgument(0, INT_MAX))->executes(ExecuteClear)))));

    CommandNode* experience = dispatcher.registerCommand(
        Literal(L"experience")
            ->requires(RequireCheats())
            ->then(Literal(L"add")->then(
                Argument(L"targets", EntityArgument(false, true))
                    ->then(Argument(L"amount", IntegerArgument(INT_MIN, INT_MAX))
                               ->executes(std::bind(ExecuteExperienceAdd, _1, _2, false))
                               ->then(Literal(L"points")->executes(std::bind(ExecuteExperienceAdd, _1, _2, false)))
                               ->then(Literal(L"levels")->executes(std::bind(ExecuteExperienceAdd, _1, _2, true))))))
            ->then(Literal(L"set")->then(
                Argument(L"targets", EntityArgument(false, true))
                    ->then(Argument(L"amount", IntegerArgument(0, INT_MAX))
                               ->executes(std::bind(ExecuteExperienceSet, _1, _2, false))
                               ->then(Literal(L"points")->executes(std::bind(ExecuteExperienceSet, _1, _2, false)))
                               ->then(Literal(L"levels")->executes(std::bind(ExecuteExperienceSet, _1, _2, true))))))
            ->then(Literal(L"query")->then(
                Argument(L"targets", EntityArgument(true, true))
                    ->then(Literal(L"points")->executes(std::bind(ExecuteExperienceQuery, _1, _2, false)))
                    ->then(Literal(L"levels")->executes(std::bind(ExecuteExperienceQuery, _1, _2, true))))));
    dispatcher.registerCommand(Literal(L"xp")->requires(RequireCheats())->redirect(experience));

    CommandNode* gameRule = Literal(L"gamerule")->requires(RequireGameMaster());
    for (size_t index = 0; index < sizeof(kGameRules) / sizeof(kGameRules[0]); ++index)
    {
        const GameRuleOption& rule = kGameRules[index];
        gameRule->then(
            Literal(rule.name)
                ->executes([&rule](CommandContext& context, CommandError*) {
                    return ExecuteGameRuleQuery(context, rule);
                })
                ->then(Argument(L"value", BoolArgument())->executes([&rule](CommandContext& context, CommandError*) {
                    return ExecuteGameRuleSet(context, rule);
                })));
    }
    dispatcher.registerCommand(gameRule);

    dispatcher.registerCommand(Literal(L"seed")->requires(RequireLevel(kLevelGameMaster))->executes(ExecuteSeed));
    dispatcher.registerCommand(
        Literal(L"spawnpoint")
            ->requires(RequireCheats())
            ->executes(ExecuteSpawnPoint)
            ->then(Argument(L"targets", EntityArgument(false, true))
                       ->executes(ExecuteSpawnPoint)
                       ->then(Argument(L"pos", BlockPosArgument())->executes(ExecuteSpawnPoint))));
    dispatcher.registerCommand(Literal(L"setworldspawn")
                                   ->requires(RequireCheats())
                                   ->executes(ExecuteSetWorldSpawn)
                                   ->then(Argument(L"pos", BlockPosArgument())->executes(ExecuteSetWorldSpawn)));

    dispatcher.registerCommand(Literal(L"stop")->requires(RequireDedicated())->executes(ExecuteStop));
    dispatcher.registerCommand(Literal(L"save-all")
                                   ->requires(RequireDedicated())
                                   ->executes(ExecuteSaveAll)
                                   ->then(Literal(L"flush")->executes(ExecuteSaveAll)));
    dispatcher.registerCommand(
        Literal(L"save-on")->requires(RequireDedicated())->executes(std::bind(ExecuteSaveToggle, _1, _2, true)));
    dispatcher.registerCommand(
        Literal(L"save-off")->requires(RequireDedicated())->executes(std::bind(ExecuteSaveToggle, _1, _2, false)));
    dispatcher.registerCommand(Literal(L"phantoms")
                                   ->requires(RequireDedicated())
                                   ->executes([](CommandContext& context, CommandError*) {
                                       return ExecutePhantoms(context, -1);
                                   })
                                   ->then(Literal(L"on")->executes([](CommandContext& context, CommandError*) {
                                       return ExecutePhantoms(context, 1);
                                   }))
                                   ->then(Literal(L"off")->executes([](CommandContext& context, CommandError*) {
                                       return ExecutePhantoms(context, 0);
                                   })));
}

PcCommand::CommandDispatcher& Dispatcher()
{
    if (!s_dispatcher)
    {
        s_dispatcher.reset(new PcCommand::CommandDispatcher());
        RegisterCommands(*s_dispatcher);
    }
    return *s_dispatcher;
}

void Run(const CommandSource& source, const std::wstring& line)
{
    PcCommand::CommandDispatcher& dispatcher = Dispatcher();
    const ParseResults parse = dispatcher.parse(line, source);
    CommandError error;
    if (dispatcher.execute(parse, source, &error))
        return;
    if (parse.nodes.empty() && source.player && !line.empty() && line[0] == L'/'
        && PcScriptsHostCommand(source.player.get(), line))
        return;
    SendFailure(source, error);
}
}

void PcCommandsHandleChat(const boost::shared_ptr<ServerPlayer>& player, const std::wstring& line)
{
    if (!player || player->mHiddenHost || gMinecraftServer == NULL)
        return;
    Run(MakePlayerSource(player), line);
}

void PcCommandsQueueConsole(const std::string& line)
{
    std::lock_guard<std::mutex> lock(s_consoleLock);
    s_consoleLines.push_back(line);
}

void PcCommandsSaveFinished()
{
    s_saveFinished = true;
}

void PcCommandsServerTick()
{
    if (gMinecraftServer == NULL || gMinecraftServer->getPlayers() == NULL)
        return;
    std::vector<std::string> lines;
    {
        std::lock_guard<std::mutex> lock(s_consoleLock);
        lines.swap(s_consoleLines);
    }
    for (size_t index = 0; index < lines.size(); ++index)
        Run(MakeConsoleSource(), WidenUtf8(lines[index]));
    if (s_saveFinished.exchange(false))
    {
        std::vector<CommandSource> requesters;
        requesters.swap(s_saveRequesters);
        for (size_t index = 0; index < requesters.size(); ++index)
            SendSuccess(requesters[index], kSaved, true);
    }
}
