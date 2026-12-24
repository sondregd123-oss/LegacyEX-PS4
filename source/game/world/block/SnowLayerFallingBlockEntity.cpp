#ifdef MINECRAFT_PC

#include "game/world/block/SnowLayerFallingBlockEntity.hpp"

#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/SnowLayerBlock.hpp"

SnowLayerFallingBlockEntity::SnowLayerFallingBlockEntity(Level* level, double x, double y, double z,
                                                         const BlockState* blockState)
    : FallingBlockEntity(level, x, y, z, blockState)
{
}

void SnowLayerFallingBlockEntity::placeBlock(Block* block, const BlockState* landedOn, const BlockPos& pos,
                                             bool inWater)
{
    if (landedOn->getBlock() != Blocks::snow_layer)
    {
        FallingBlockEntity::placeBlock(block, landedOn, pos, inWater);
        return;
    }

    int fallingLayers = mBlockState->getValue(SnowLayerBlock::LAYERS);
    int landedLayers = landedOn->getValue(SnowLayerBlock::LAYERS);
    int totalLayers = fallingLayers + landedLayers;
    mBlockState = mBlockState->setValue(SnowLayerBlock::LAYERS, totalLayers < 9 ? totalLayers : 8);

    int remainingLayers = totalLayers < 9 ? 0 : (totalLayers & 7);
    if (landedLayers != 8)
    {
        FallingBlockEntity::placeBlock(block, landedOn, pos, inWater);
    }

    if (remainingLayers != 0)
    {
        mBlockState = mBlockState->setValue(SnowLayerBlock::LAYERS, remainingLayers);
        FallingBlockEntity::placeBlock(block, landedOn, pos.above(), inWater);
    }
}

#endif
