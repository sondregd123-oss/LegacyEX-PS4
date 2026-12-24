#ifndef PLATFORM_PC_PCSAVEREGIONS_HPP
#define PLATFORM_PC_PCSAVEREGIONS_HPP

#include <stddef.h>

#include <string>
#include <vector>

enum PcSaveWriteResult
{
    ePcSaveWrite_Complete,
    ePcSaveWrite_StorageFull,
    ePcSaveWrite_Failed
};

std::string PcSaveRegionDirectory(const std::string& saveName);
std::string PcSaveFilePath(const std::string& saveName);
bool PcListDirectory(const std::string& path, std::vector<std::string>* names);
void PcSaveRegionsDelete(const std::string& saveName);
bool PcSaveRegionsCopy(const std::string& fromSave, const std::string& toSave);

PcSaveWriteResult PcSaveWriteFiles(const std::string& saveName, const void* saveData, size_t saveSize,
                                   const void* metadata, size_t metadataSize);

bool PcSaveWaitForRunningSave();

void PcSaveRegionsReportOrphans();

#endif
