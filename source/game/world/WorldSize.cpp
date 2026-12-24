#include "game/world/WorldSize.hpp"

#ifdef MINECRAFT_PC

static const int WORLD_WIDTHS[eWorldSize_Count] = {54, 54, 64, 192, 320, 640};
static const int HELL_SCALES[eWorldSize_Count] = {3, 3, 3, 6, 8, 8};

EWorldSize WorldSize::fromOption(int option)
{
    if (option < eWorldSize_Classic || option >= eWorldSize_Count)
        return eWorldSize_Classic;
    return static_cast<EWorldSize>(option);
}

EWorldSize WorldSize::fromWidth(int xzSize)
{
    for (int size = eWorldSize_Classic; size < eWorldSize_Count; ++size)
    {
        if (WORLD_WIDTHS[size] == xzSize)
            return static_cast<EWorldSize>(size);
    }
    return eWorldSize_Unknown;
}

int WorldSize::getWidth(EWorldSize size)
{
    return WORLD_WIDTHS[size];
}

int WorldSize::getHellScale(EWorldSize size)
{
    return HELL_SCALES[size];
}

int WorldSize::getNetherWidth(int xzSize, int hellScale)
{
    return (xzSize + hellScale - 1) / hellScale;
}

bool WorldSize::reachesEarlierChunks(int chunkX, int chunkZ, int earlierWidth)
{
    static const int STRUCTURE_REACH = 7;

    if (earlierWidth <= 0)
        return false;
    const int first = -(earlierWidth / 2) - STRUCTURE_REACH;
    const int last = earlierWidth / 2 - 1 + STRUCTURE_REACH;
    return chunkX >= first && chunkX <= last && chunkZ >= first && chunkZ <= last;
}

#endif
