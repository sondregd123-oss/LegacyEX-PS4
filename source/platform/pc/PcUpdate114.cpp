#include "platform/pc/PcUpdate114.hpp"
#include "game/core/SharedConstants.hpp"

#include "platform/pc/PcMods.hpp"
#include "game/core/CConsoleMinecraftApp.hpp"
#include "platform/pc/PcPaths.hpp"

#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>
#include <map>

namespace
{
const char FOLDER[] = "Update114";
const char MARKER[] = "update.txt";

bool enabled = false;

std::map<std::string, std::string> files;

std::string Key(const std::string& path)
{
    std::string key;
    for (size_t i = 0; i < path.size(); i++)
    {
        char c = path[i];
        if (c == '\\')
            c = '/';
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
        if (c == '/' && (key.empty() || key[key.size() - 1] == '/'))
            continue;
        key += c;
    }
    return key;
}

bool IsDirectory(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

void AddFolder(const std::string& folder, const std::string& relative, int depth)
{
    if (depth > 32)
        return;
    DIR* dir = opendir(folder.c_str());
    if (dir == 0)
        return;
    struct dirent* entry;
    while ((entry = readdir(dir)) != 0)
    {
        if (entry->d_name[0] == '.')
            continue;
        std::string path = folder + "/" + entry->d_name;
        std::string child = relative.empty() ? entry->d_name : relative + "/" + entry->d_name;
        if (IsDirectory(path))
            AddFolder(path, child, depth + 1);
        else
            files[Key(child)] = path;
    }
    closedir(dir);
}
}

void PcUpdate114Load()
{
    files.clear();
    std::string root = PcContentRoot() + "/" + FOLDER;
    FILE* marker = fopen((root + "/" + MARKER).c_str(), "rb");
    enabled = marker != 0;
    if (!enabled)
    {
        printf("[pc] 1.14 content: not installed (%s/%s missing), staying at TU75\n", root.c_str(), MARKER);
        return;
    }
    fclose(marker);
    AddFolder(root, "", 0);
    files.erase(Key(MARKER));
    printf("[pc] 1.14 content: on, %u files from %s\n", (unsigned int)files.size(), root.c_str());
}

bool PcUpdate114Enabled()
{
    return enabled;
}

bool PcShieldsEnabled()
{
    return enabled && !gApp.GetSwordBlocking();
}

short PcUpdate114ProtocolVersion()
{
    return enabled ? 0x970 : SharedConstants::NETWORK_PROTOCOL_VERSION;
}

std::string PcUpdate114FindContent(const std::string& path)
{
    std::map<std::string, std::string>::const_iterator it = files.find(Key(path));
    if (it == files.end())
        return std::string();
    return it->second;
}

void PcUpdate114ArchiveFiles(const std::string& arcPath, std::vector<PcModArchiveFile>* found)
{
    if (files.empty())
        return;
    std::string prefix = Key(arcPath) + "/";
    for (std::map<std::string, std::string>::const_iterator it = files.lower_bound(prefix);
         it != files.end() && it->first.compare(0, prefix.size(), prefix) == 0; ++it)
    {
        std::string inside = it->first.substr(prefix.size());
        std::wstring name;
        for (size_t i = 0; i < inside.size(); i++)
            name += (wchar_t)(inside[i] == '/' ? L'\\' : (unsigned char)inside[i]);

        bool modHasIt = false;
        for (size_t i = 0; i < found->size(); i++)
        {
            if (Key(std::string((*found)[i].name.begin(), (*found)[i].name.end())) == inside)
                modHasIt = true;
        }
        if (modHasIt)
            continue;

        PcModArchiveFile file;
        file.name = name;
        file.path = it->second;
        found->push_back(file);
    }
}

unsigned int PcUpdate114SaveBuild()
{
    if (enabled)
        return 2415;
    return EXTRA_DATA_SAVE_BUILD;
}

bool PcUpdate114RefusesSave(const unsigned char* thumbnail, unsigned int size)
{
    if (enabled || thumbnail == NULL || size == 0)
        return false;
    CMinecraftApp::PngTagData tagData;
    gApp.GetImageTextData(thumbnail, size, &tagData);
    if ((tagData.flags & CMinecraftApp::PngTagData::eFlag_ExtraData) == 0)
        return false;
    return gApp.GetExtraGameData(tagData.extraData, eGameExtraData_SaveBuild) > EXTRA_DATA_SAVE_BUILD;
}
