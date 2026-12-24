#ifndef GAME_WORLD_BLOCK_SMOKERBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_SMOKERBLOCKENTITY_HPP

#include "game/world/block/FurnaceBlockEntity.hpp"

class SmokerBlockEntity : public FurnaceBlockEntity
{
public:
    SmokerBlockEntity();

    static BlockEntity* create();
    virtual int getCookTime();
    virtual int getTypeId(bool large);
    virtual uint64_t GetType();
};

#endif
