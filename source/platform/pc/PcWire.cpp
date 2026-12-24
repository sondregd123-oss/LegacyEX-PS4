#include "platform/pc/PcWire.hpp"

#include "game/network/INetworkPlayer.hpp"
#include "platform/pc/PcNetworkSession.hpp"
#include "platform/pc/PcRebornLink.hpp"
#include "platform/pc/PcUpdate114.hpp"

static thread_local bool consoleWire = false;

bool PcWireConsole()
{
    return consoleWire;
}

void PcWireSetConsole(bool console)
{
    consoleWire = console;
}

bool PcWire114()
{
    return PcUpdate114Enabled() && !consoleWire;
}

bool PcWirePlayerIsConsole(INetworkPlayer* player)
{
    if (player == 0 || PcRebornPort() == 0)
        return false;
    return PcNetworkSession::IsRebornSmallId(player->GetSmallId());
}
