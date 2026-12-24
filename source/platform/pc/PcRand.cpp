#include "platform/pc/PcRand.hpp"

#include <mutex>

static std::mutex gRandLock;
static unsigned int gRandState = 1;

int PcSharedRand()
{
    std::lock_guard<std::mutex> lock(gRandLock);
    gRandState = gRandState * 1103515245 + 12345;
    return (int)((gRandState >> 16) & 0x7fff);
}
