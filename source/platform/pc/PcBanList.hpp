#ifndef PLATFORM_PC_PCBANLIST_HPP
#define PLATFORM_PC_PCBANLIST_HPP

#include <string>
#include <vector>

class INetworkPlayer;

struct PcBanEntry
{
    std::string uuid;
    std::wstring name;
    std::wstring source;
    std::wstring reason;
};

std::vector<PcBanEntry> PcBanListRead();
bool PcBanListWrite(const std::vector<PcBanEntry>& entries);
bool PcBanListContains(const std::string& uuid);
bool PcBanListIsBanned(INetworkPlayer* player);

#endif
