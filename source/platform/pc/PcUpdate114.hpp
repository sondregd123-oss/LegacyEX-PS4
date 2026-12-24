#ifndef PLATFORM_PC_PCUPDATE114_HPP
#define PLATFORM_PC_PCUPDATE114_HPP

#include <string>
#include <vector>

struct PcModArchiveFile;

void PcUpdate114Load();
bool PcUpdate114Enabled();

bool PcShieldsEnabled();
std::string PcUpdate114FindContent(const std::string& path);

short PcUpdate114ProtocolVersion();

unsigned int PcUpdate114SaveBuild();
bool PcUpdate114RefusesSave(const unsigned char* thumbnail, unsigned int size);
void PcUpdate114ArchiveFiles(const std::string& arcPath, std::vector<PcModArchiveFile>* files);

#endif
