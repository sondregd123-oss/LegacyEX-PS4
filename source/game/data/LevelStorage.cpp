#include "game/data/LevelStorage.hpp"

ConsoleSaveFile* LevelStorage::getSaveFile()
{
    return NULL;
}

void LevelStorage::flushSaveFile(bool bForce)
{
}

int LevelStorage::getAuxValueForMap(PlayerUID uid, int dimension, int x, int z, int scale)
{
    return 0;
}

#ifdef MINECRAFT_PC
int LevelStorage::getAuxValueForLockedMap(PlayerUID, int, int*)
{
    return 0;
}
#endif
