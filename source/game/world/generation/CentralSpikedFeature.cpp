#include "game/world/generation/CentralSpikedFeature.hpp"

#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/SweetBerryBushBlock.hpp"

CentralSpikedFeature::CentralSpikedFeature(Block* block) : Feature(false), mBlock(block)
{
}

bool CentralSpikedFeature::place(Level* level, Random& random, const BlockPos& origin)
{
    for (int i = 0; i < 64; ++i)
    {
        int dx = random.nextInt(8) - random.nextInt(8);
        int dy = random.nextInt(4) - random.nextInt(4);
        int dz = random.nextInt(8) - random.nextInt(8);
        BlockPos pos = origin.offset(dx, dy, dz);
        if (!level->isEmptyBlock(pos) || level->getBlockState(pos.below())->getBlock() != Blocks::grass)
            continue;
        const BlockState* state = mBlock->defaultBlockState();
        if (!mBlock->canSurvive(level, pos, state))
            continue;
        if (mBlock == Blocks::sweet_berry_bush)
            state = state->setValue(SweetBerryBushBlock::AGE, random.nextInt(4));
        level->setBlock(pos, state, 2, false);
    }
    return true;
}
