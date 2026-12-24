#ifndef GAME_WORLD_WORLDSIZE_HPP
#define GAME_WORLD_WORLDSIZE_HPP

#ifdef MINECRAFT_PC

enum EWorldSize
{
    eWorldSize_Unknown = 0,
    eWorldSize_Classic,
    eWorldSize_Small,
    eWorldSize_Medium,
    eWorldSize_Large,
    eWorldSize_Massive,
    eWorldSize_Count
};

class WorldSize
{
public:
    static EWorldSize fromOption(int option);
    static EWorldSize fromWidth(int xzSize);
    static int getWidth(EWorldSize size);
    static int getHellScale(EWorldSize size);
    static int getNetherWidth(int xzSize, int hellScale);
    static bool reachesEarlierChunks(int chunkX, int chunkZ, int earlierWidth);
};

#endif

#endif
