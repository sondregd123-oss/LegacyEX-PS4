#ifndef PLATFORM_PC_PCDEDICATED_HPP
#define PLATFORM_PC_PCDEDICATED_HPP

#include <string>

#include <boost/shared_ptr.hpp>

bool PcIsDedicatedServer();
void PcSetDedicatedServer(bool dedicated);
void PcSetDedicatedSaveMinutes(int minutes);
void PcDedicatedTick();
bool PcDedicatedStopRequested();

class INetworkPlayer;
class ServerPlayer;
bool PcIsHiddenHost(INetworkPlayer* player);
bool PcIsServerOperator(INetworkPlayer* player);
bool PcPhantomsEnabled();
void PcSetPhantomsEnabled(bool enabled);
int PcMaxPlayers();
void PcSetMaxPlayers(int players);

void PcDedicatedRequestStop();
void PcDedicatedRequestSave();
bool PcDedicatedAutoSaveEnabled();
void PcDedicatedSetAutoSave(bool enabled);

bool PcServerPlayerUuid(const boost::shared_ptr<ServerPlayer>& player, std::string* uuid);
bool PcOperatorListed(const std::string& uuid);
bool PcSetOperatorListed(const std::string& uuid, const std::wstring& name, bool listed);
bool PcFindListedOperator(const std::wstring& name, std::string* uuid, std::wstring* listedName);
void PcApplyOperatorPrivileges(const boost::shared_ptr<ServerPlayer>& player, bool on);

#endif
