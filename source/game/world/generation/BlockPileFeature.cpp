#include "game/world/generation/BlockPileFeature.hpp"

#include "game/core/Direction.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/LevelType.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/EnumProperty.hpp"
#include "game/world/block/RotatedPillarBlock.hpp"

BlockPileFeature::BlockPileFeature(Block* block) : Feature(false), mBlock(block)
{
}

bool BlockPileFeature::place(Level* level, Random& random, const BlockPos& origin)
{
    if (origin.y < 5 && level->getLevelData()->getGeneratorType() != LevelType::FLAT)
        return false;

    int sizeX = 2 + random.nextInt(2);
    int sizeZ = 2 + random.nextInt(2);
    for (int x = origin.x - sizeX; x <= origin.x + sizeX; ++x)
    {
        for (int y = origin.y; y <= origin.y + 1; ++y)
        {
            for (int z = origin.z - sizeZ; z <= origin.z + sizeZ; ++z)
            {
                int dx = origin.x - x;
                int dz = origin.z - z;
                float limit = random.nextFloat() * 10.0f;
                limit += random.nextFloat() * -6.0f;
                if ((float)(dx * dx + dz * dz) <= limit || random.nextFloat() < 0.031f)
                    tryPlaceBlock(level, BlockPos(x, y, z), random);
            }
        }
    }
    return true;
}

void BlockPileFeature::tryPlaceBlock(Level* level, const BlockPos& pos, Random& random)
{
    const BlockState* below = level->getBlockState(pos.below());
    bool canStand = below->getBlock() != Blocks::air && below->getBlock() != Blocks::grass_path;
    if (canStand && level->isEmptyBlock(pos))
        level->setBlock(pos, getBlockState(random), 2, false);
}

const BlockState* BlockPileFeature::getBlockState(Random& random)
{
    if (mBlock == Blocks::hay_block)
    {
        int axis = random.nextInt(3);
        Direction::Axis* value = axis == 1 ? Direction::Axis::Y : axis == 0 ? Direction::Axis::X : Direction::Axis::Z;
        return mBlock->defaultBlockState()->setValue(gRotatedPillarBlockAxisProperty, value);
    }
    if (mBlock == Blocks::packed_ice)
    {
        if (random.nextInt(7) == 0)
            return Blocks::blue_ice->defaultBlockState();
        return mBlock->defaultBlockState();
    }
    if (mBlock == Blocks::pumpkin)
    {
        if (random.nextFloat() >= 0.95f)
            return Blocks::carved_pumpkin->defaultBlockState();
        return mBlock->defaultBlockState();
    }
    return mBlock->defaultBlockState();
}
