#ifndef PLATFORM_PC_PCCOMMANDS_HPP
#define PLATFORM_PC_PCCOMMANDS_HPP

#include <string>

#include <boost/shared_ptr.hpp>

class ServerPlayer;

void PcCommandsHandleChat(const boost::shared_ptr<ServerPlayer>& player, const std::wstring& line);
void PcCommandsQueueConsole(const std::string& line);
void PcCommandsServerTick();
void PcCommandsSaveFinished();

#endif
