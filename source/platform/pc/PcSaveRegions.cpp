#include "platform/pc/PcSaveRegions.hpp"

#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcPaths.hpp"
#include "platform/wiiu/C4JStorage.hpp"

#include <dirent.h>
#include <errno.h>
#include <nn/act/client_cpp.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

extern C4JStorage* gStorage;

namespace
{
const char REGION_DIRECTORY_SUFFIX[] = ".regions";
const char METADATA_SUFFIX[] = ".ext";
const char TEMPORARY_SUFFIX[] = ".saving";
const char UNSAVED_SUFFIX[] = ".unsaved";
const char WORK_SUFFIX[] = ".work";

const int REPLACE_ATTEMPTS = 20;
const unsigned int REPLACE_RETRY_MILLISECONDS = 50;

const unsigned int RUNNING_SAVE_WAIT_MILLISECONDS = 60000;
const unsigned int FINISHED_SAVE_WAIT_MILLISECONDS = 2000;
const unsigned int SAVE_POLL_MILLISECONDS = 5;

const size_t ORPHAN_REPORT_LIMIT = 10;

bool EndsWith(const std::string& text, const char* suffix)
{
    const size_t length = strlen(suffix);
    return text.size() > length && text.compare(text.size() - length, length, suffix) == 0;
}

std::string AccountDirectory()
{
    char account[16];
    snprintf(account, sizeof(account), "%08x", 0x80000000u | nn::act::GetSlotNo());
    return PcSaveRoot() + "/" + account;
}

bool FileExists(const std::string& path)
{
    struct stat information;
    return stat(path.c_str(), &information) == 0 && !S_ISDIR(information.st_mode);
}

bool WriteWholeFile(const std::string& path, const void* data, size_t size, bool* storageFull)
{
    FILE* file = fopen(path.c_str(), "wb");
    if (file == NULL)
    {
        *storageFull = errno == ENOSPC;
        return false;
    }
    bool written = size == 0 || fwrite(data, 1, size, file) == size;
    written = written && PcOsSyncFile(file);
    if (!written)
        *storageFull = errno == ENOSPC;
    written = fclose(file) == 0 && written;
    return written;
}

bool ReplaceFileWithRetries(const std::string& from, const std::string& to)
{
    for (int attempt = 0; attempt < REPLACE_ATTEMPTS; ++attempt)
    {
        if (PcOsReplaceFile(from.c_str(), to.c_str()))
            return true;
        PcOsSleepMilliseconds(REPLACE_RETRY_MILLISECONDS);
    }
    return false;
}

bool CopyFile(const std::string& from, const std::string& to)
{
    FILE* input = fopen(from.c_str(), "rb");
    if (input == NULL)
        return false;
    FILE* output = fopen(to.c_str(), "wb");
    if (output == NULL)
    {
        fclose(input);
        return false;
    }
    static char buf[1 << 16];
    bool ok = true;
    for (;;)
    {
        size_t n = fread(buf, 1, sizeof(buf), input);
        if (n == 0)
            break;
        if (fwrite(buf, 1, n, output) != n)
        {
            ok = false;
            break;
        }
    }
    ok = ok && !ferror(input);
    fclose(input);
    ok = fclose(output) == 0 && ok;
    return ok;
}
}

std::string PcSaveRegionDirectory(const std::string& saveName)
{
    return AccountDirectory() + "/" + saveName + REGION_DIRECTORY_SUFFIX;
}

std::string PcSaveFilePath(const std::string& saveName)
{
    return AccountDirectory() + "/" + saveName;
}

PcSaveWriteResult PcSaveWriteFiles(const std::string& saveName, const void* saveData, size_t saveSize,
                                   const void* metadata, size_t metadataSize)
{
    if (saveName.empty() || saveData == NULL || saveSize == 0)
    {
        printf("[pc] save: nothing to write for \"%s\"; the previous save is kept\n", saveName.c_str());
        fflush(stdout);
        return ePcSaveWrite_Failed;
    }
    PcOsMakeDirectory(PcSaveRoot().c_str());
    PcOsMakeDirectory(AccountDirectory().c_str());
    const std::string savePath = PcSaveFilePath(saveName);
    const std::string metadataPath = savePath + METADATA_SUFFIX;
    const std::string saveTemporary = savePath + TEMPORARY_SUFFIX;
    const std::string metadataTemporary = metadataPath + TEMPORARY_SUFFIX;

    bool storageFull = false;
    if (!WriteWholeFile(saveTemporary, saveData, saveSize, &storageFull)
        || !WriteWholeFile(metadataTemporary, metadata, metadataSize, &storageFull))
    {
        PcOsRemoveFile(saveTemporary.c_str());
        PcOsRemoveFile(metadataTemporary.c_str());
        printf("[pc] save: could not write %s (%s); the previous save is kept\n", savePath.c_str(),
               storageFull ? "the disk is full" : strerror(errno));
        fflush(stdout);
        return storageFull ? ePcSaveWrite_StorageFull : ePcSaveWrite_Failed;
    }

    if (!ReplaceFileWithRetries(saveTemporary, savePath))
    {
        PcOsRemoveFile(saveTemporary.c_str());
        PcOsRemoveFile(metadataTemporary.c_str());
        printf("[pc] save: could not replace %s; the previous save is kept\n", savePath.c_str());
        fflush(stdout);
        return ePcSaveWrite_Failed;
    }
    if (!ReplaceFileWithRetries(metadataTemporary, metadataPath))
    {
        PcOsRemoveFile(metadataTemporary.c_str());
        printf("[pc] save: the world is saved, but %s could not be replaced\n", metadataPath.c_str());
        fflush(stdout);
        return FileExists(metadataPath) ? ePcSaveWrite_Complete : ePcSaveWrite_Failed;
    }
    return ePcSaveWrite_Complete;
}

bool PcSaveWaitForRunningSave()
{
    if (gStorage == NULL)
        return true;
    unsigned int waited = 0;
    while (gStorage->GetSaveState() == C4JStorage::ESaveGame_Save && waited < RUNNING_SAVE_WAIT_MILLISECONDS)
    {
        PcOsSleepMilliseconds(SAVE_POLL_MILLISECONDS);
        waited += SAVE_POLL_MILLISECONDS;
    }
    if (gStorage->GetSaveState() == C4JStorage::ESaveGame_Save)
    {
        printf("[pc] save: the save before this one is still being written after %ums; this one is skipped\n", waited);
        fflush(stdout);
        return false;
    }
    unsigned int finishing = 0;
    while ((gStorage->GetSaveState() == C4JStorage::ESaveGame_SaveComplete
            || gStorage->GetSaveState() == C4JStorage::ESaveGame_SaveFailed)
           && finishing < FINISHED_SAVE_WAIT_MILLISECONDS)
    {
        PcOsSleepMilliseconds(SAVE_POLL_MILLISECONDS);
        finishing += SAVE_POLL_MILLISECONDS;
    }
    if (waited + finishing >= 100)
    {
        printf("[pc] save: waited %ums for the save before this one\n", waited + finishing);
        fflush(stdout);
    }
    return true;
}

void PcSaveRegionsReportOrphans()
{
    static bool reported = false;
    if (reported)
        return;
    reported = true;
    const std::string account = AccountDirectory();
    std::vector<std::string> names;
    if (!PcListDirectory(account, &names))
        return;
    size_t orphans = 0;
    for (size_t i = 0; i < names.size(); ++i)
    {
        const std::string& name = names[i];
        if (!EndsWith(name, REGION_DIRECTORY_SUFFIX))
            continue;
        const std::string saveName = name.substr(0, name.size() - strlen(REGION_DIRECTORY_SUFFIX));
        if (FileExists(account + "/" + saveName))
            continue;
        std::vector<std::string> files;
        PcListDirectory(account + "/" + name, &files);
        if (files.empty())
            continue;
        if (++orphans <= ORPHAN_REPORT_LIMIT)
            printf("[pc] save: %s holds %u chunk files but has no save file named %s\n", (account + "/" + name).c_str(),
                   (unsigned int)files.size(), saveName.c_str());
    }
    if (orphans > ORPHAN_REPORT_LIMIT)
        printf("[pc] save: and %u more region folders without a save file\n", (unsigned int)(orphans - ORPHAN_REPORT_LIMIT));
    if (orphans != 0)
        fflush(stdout);
}

bool PcListDirectory(const std::string& path, std::vector<std::string>* names)
{
    DIR* dir = opendir(path.c_str());
    if (dir == NULL)
        return false;
    struct dirent* e;
    while ((e = readdir(dir)) != NULL)
    {
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0)
            names->push_back(e->d_name);
    }
    closedir(dir);
    return true;
}

void PcSaveRegionsDelete(const std::string& saveName)
{
    if (saveName.empty())
        return;
    const std::string savePath = PcSaveFilePath(saveName);
    PcOsRemoveFile((savePath + TEMPORARY_SUFFIX).c_str());
    PcOsRemoveFile((savePath + METADATA_SUFFIX + TEMPORARY_SUFFIX).c_str());

    const std::string directory = PcSaveRegionDirectory(saveName);
    std::vector<std::string> names;
    if (!PcListDirectory(directory, &names))
        return;
    for (size_t i = 0; i < names.size(); ++i)
        PcOsRemoveFile((directory + "/" + names[i]).c_str());
    PcOsRemoveDirectory(directory.c_str());
}

bool PcSaveRegionsCopy(const std::string& fromSave, const std::string& toSave)
{
    const std::string from = PcSaveRegionDirectory(fromSave);
    std::vector<std::string> names;
    if (!PcListDirectory(from, &names))
        return true;
    const std::string to = PcSaveRegionDirectory(toSave);
    PcOsMakeDirectory(to.c_str());
    bool ok = true;
    for (size_t i = 0; i < names.size(); ++i)
    {
        const std::string& name = names[i];
        if (EndsWith(name, WORK_SUFFIX) || EndsWith(name, UNSAVED_SUFFIX))
            continue;
        ok = CopyFile(from + "/" + name, to + "/" + name) && ok;
    }
    return ok;
}
