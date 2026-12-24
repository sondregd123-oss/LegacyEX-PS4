#ifndef PLATFORM_PC_PCWIRE_HPP
#define PLATFORM_PC_PCWIRE_HPP

class INetworkPlayer;

bool PcWireConsole();
void PcWireSetConsole(bool console);

bool PcWire114();

bool PcWirePlayerIsConsole(INetworkPlayer* player);

const short kPcWireConsoleProtocolVersion = 0x881;

#endif
