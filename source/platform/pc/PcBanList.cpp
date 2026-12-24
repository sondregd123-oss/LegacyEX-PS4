#include "platform/pc/PcBanList.hpp"

#include "game/network/INetworkPlayer.hpp"
#include "platform/pc/PcCommandParser.hpp"
#include "platform/pc/PcNetworkSession.hpp"
#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcPaths.hpp"

#include <cstdio>
#include <cstring>

namespace
{
const char kBanFileName[] = "/banned-players.txt";

std::string BanListPath()
{
    return PcSaveRoot() + kBanFileName;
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

std::string CleanField(const std::wstring& text)
{
    std::string field = PcCommand::NarrowUtf8(text);
    for (size_t index = 0; index < field.size(); ++index)
        if (field[index] == '\t' || field[index] == '\n' || field[index] == '\r')
            field[index] = ' ';
    return field;
}

std::vector<std::string> SplitTabs(const std::string& line)
{
    std::vector<std::string> fields;
    size_t start = 0;
    for (;;)
    {
        const size_t tab = line.find('\t', start);
        fields.push_back(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start));
        if (tab == std::string::npos)
            break;
        start = tab + 1;
    }
    return fields;
}
}

std::vector<PcBanEntry> PcBanListRead()
{
    std::vector<PcBanEntry> entries;
    FILE* file = fopen(BanListPath().c_str(), "rb");
    if (file == NULL)
        return entries;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), file) != NULL)
    {
        std::string line(buffer);
        while (!line.empty() && (line[line.size() - 1] == '\n' || line[line.size() - 1] == '\r'))
            line.erase(line.size() - 1);
        if (line.empty() || line[0] == '#')
            continue;
        const std::vector<std::string> fields = SplitTabs(line);
        if (fields[0].size() != 32)
            continue;
        PcBanEntry entry;
        entry.uuid = fields[0];
        entry.name = fields.size() > 1 ? PcCommand::WidenUtf8(fields[1]) : std::wstring();
        entry.source = fields.size() > 2 ? PcCommand::WidenUtf8(fields[2]) : std::wstring(L"Server");
        entry.reason = fields.size() > 3 ? PcCommand::WidenUtf8(fields[3]) : std::wstring(L"Banned by an operator.");
        entries.push_back(entry);
    }
    fclose(file);
    return entries;
}

bool PcBanListWrite(const std::vector<PcBanEntry>& entries)
{
    const std::string path = BanListPath();
    const std::string temporaryPath = path + ".tmp";
    FILE* file = fopen(temporaryPath.c_str(), "wb");
    if (file == NULL)
        return false;
    fprintf(file, "# Players banned with /ban: identity uuid, name, banned by, reason (tab separated).\n");
    for (size_t index = 0; index < entries.size(); ++index)
    {
        const PcBanEntry& entry = entries[index];
        fprintf(file, "%s\t%s\t%s\t%s\n", entry.uuid.c_str(), CleanField(entry.name).c_str(),
                CleanField(entry.source).c_str(), CleanField(entry.reason).c_str());
    }
    const bool closed = fclose(file) == 0;
    return closed && PcOsReplaceFile(temporaryPath.c_str(), path.c_str());
}

bool PcBanListContains(const std::string& uuid)
{
    const std::vector<PcBanEntry> entries = PcBanListRead();
    for (size_t index = 0; index < entries.size(); ++index)
        if (entries[index].uuid == uuid)
            return true;
    return false;
}

bool PcBanListIsBanned(INetworkPlayer* player)
{
    unsigned char uuid[16];
    if (player == NULL || player->IsLocal() || !PcNetworkSession::VerifiedUuid(player->GetSmallId(), uuid))
        return false;
    return PcBanListContains(FormatUuid(uuid));
}
