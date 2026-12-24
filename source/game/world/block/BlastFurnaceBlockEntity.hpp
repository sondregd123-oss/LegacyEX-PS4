#ifndef GAME_WORLD_BLOCK_BLAST_FURNACEBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_BLAST_FURNACEBLOCKENTITY_HPP

#include "game/world/block/FurnaceBlockEntity.hpp"

class BlastFurnaceBlockEntity : public FurnaceBlockEntity
{
public:
    BlastFurnaceBlockEntity();

    static BlockEntity* create();
    virtual int getCookTime();
    virtual int getTypeId(bool large);
    virtual uint64_t GetType();
};

#endif
