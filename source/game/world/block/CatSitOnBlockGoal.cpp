#include "game/world/block/CatSitOnBlockGoal.hpp"

#include <boost/shared_ptr.hpp>

#include "game/core/Cat.hpp"
#include "game/entity/ai/SitGoal.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BedBlock.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockEntity.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/ChestBlockEntity.hpp"

CatSitOnBlockGoal::CatSitOnBlockGoal(Cat* cat, double speedModifier)
    : MoveToBlockGoal(cat, speedModifier, 8, 1, 0.75),
      mCat(cat)
{
}

CatSitOnBlockGoal::~CatSitOnBlockGoal()
{
}

bool CatSitOnBlockGoal::canUse()
{
    return mCat->isTame() && !mCat->isSitting() && MoveToBlockGoal::canUse();
}

void CatSitOnBlockGoal::start()
{
    MoveToBlockGoal::start();
    mCat->getSitGoal()->wantToSit(false);
    mCat->setSittingOnBlock(true);
}

void CatSitOnBlockGoal::stop()
{
    Goal::stop();
    mCat->setSitting(false);
    mCat->setSittingOnBlock(false);
}

void CatSitOnBlockGoal::tick()
{
    MoveToBlockGoal::tick();
    mCat->getSitGoal()->wantToSit(false);
    if (!MoveToBlockGoal::isReachedTarget())
    {
        mCat->setSitting(false);
        return;
    }

    if (!mCat->isSitting())
        mCat->setSitting(true);
}

bool CatSitOnBlockGoal::isValidTarget(Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    Block* block = state->getBlock();
    if (block == Blocks::chest)
    {
        boost::shared_ptr<ChestBlockEntity> chest = boost::dynamic_pointer_cast<ChestBlockEntity>(
            level->getBlockEntity(pos));
        if (chest != NULL && chest->mOpenCount < 1)
            return true;
    }
    else if (block == Blocks::lit_furnace)
    {
        return true;
    }
    else if (block == Blocks::bed && state->getValue(BedBlock::PART) != &gBedHead)
    {
        return true;
    }

    return false;
}
