#ifndef GAME_WORLD_BLOCK_SNOWLAYERFALLINGBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_SNOWLAYERFALLINGBLOCKENTITY_HPP

#ifdef MINECRAFT_PC

#include "game/world/block/FallingBlockEntity.hpp"

class SnowLayerFallingBlockEntity : public FallingBlockEntity
{
public:
    SnowLayerFallingBlockEntity(Level* level, double x, double y, double z, const BlockState* blockState);

    virtual void placeBlock(Block* block, const BlockState* landedOn, const BlockPos& pos, bool inWater);
};

#endif

#endif
