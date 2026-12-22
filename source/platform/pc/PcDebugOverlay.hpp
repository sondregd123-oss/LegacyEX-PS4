#ifndef PLATFORM_PC_PCDEBUGOVERLAY_HPP
#define PLATFORM_PC_PCDEBUGOVERLAY_HPP

#include <string>
#include <vector>

class Minecraft;

#ifdef PC_PS4
struct PcPs4Stats
{
    float draws;
    float cpuMs;
    float waitMs;
    unsigned int systemFreeMb;
    unsigned int videoUsedMb;
    unsigned int videoPeakMb;
    unsigned int buffers;
};
void PcPs4GetStats(PcPs4Stats* stats);
#endif

void PcDebugOverlayToggle();
void PcDebugOverlayFrame();
bool PcDebugOverlayLines(Minecraft* minecraft, std::vector<std::wstring>* left, std::vector<std::wstring>* right);

#endif
