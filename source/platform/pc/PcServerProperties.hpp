#ifndef PLATFORM_PC_PCSERVERPROPERTIES_HPP
#define PLATFORM_PC_PCSERVERPROPERTIES_HPP

#include <string>
#include <vector>

bool PcServerPropertiesLoad(const std::string& path, std::vector<std::string>* arguments, bool* created);

#endif
