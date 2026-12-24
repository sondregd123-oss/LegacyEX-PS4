#include "game/world/generation/BambooFeature.hpp"

#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BambooBlock.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"

BambooFeature::BambooFeature() : Feature(false)
{
}

bool BambooFeature::place(Level* level, Random& random, const BlockPos& origin)
{
    const BlockState* trunk = Blocks::bamboo->defaultBlockState()->setValue(BambooBlock::THICKNESS, 1);
    const BlockState* largeLeaves = trunk->setValue(BambooBlock::LEAF_SIZE, 2);
    const BlockState* smallLeaves = trunk->setValue(BambooBlock::LEAF_SIZE, 1);

    if (!level->isEmptyBlock(origin))
        return false;
    if (!Blocks::bamboo->canSurvive(level, origin, Blocks::bamboo->defaultBlockState()))
        return false;
    Block* ground = level->getBlock(origin.below());
    if (ground != Blocks::grass && ground != Blocks::dirt)
        return false;

    unsigned int seed = BambooBlock::getColumnSeed(BlockPos(origin.x, 0, origin.z));
    int height = random.nextInt(static_cast<int>((seed >> 24) % 5) | 8) + 5;
    BlockPos top = origin;
    for (int i = 0; i < height && level->isEmptyBlock(top); ++i)
    {
        level->setBlock(top, trunk, Block::UPDATE_CLIENTS, false);
        top = top.above();
    }

    if (top.y - origin.y >= 3)
    {
        level->setBlock(top, largeLeaves, Block::UPDATE_CLIENTS, false);
        level->setBlock(top.below(), largeLeaves, Block::UPDATE_CLIENTS, false);
        level->setBlock(top.below(2), smallLeaves, Block::UPDATE_CLIENTS, false);
    }
    return true;
}
