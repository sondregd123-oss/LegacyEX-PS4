#include "game/entity/ai/PetSleepWithOwnerGoal.hpp"

#include <cmath>

#include "game/core/Cat.hpp"
#include "game/core/Mth.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BedBlock.hpp"
#include "game/world/block/BedBlockEntity.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/core/Direction.hpp"
#include "game/world/generation/Player.hpp"

static const int ON_BED_TICKS = 10;

PetSleepWithOwnerGoal::PetSleepWithOwnerGoal(Cat* cat)
    : MoveToBlockGoal(cat, 1.2, 8, 10, 1.0),
      mCat(cat),
      mOnBedTicks(0)
{
}

PetSleepWithOwnerGoal::~PetSleepWithOwnerGoal()
{
}

boost::shared_ptr<Player> PetSleepWithOwnerGoal::getSleepingOwner()
{
    boost::shared_ptr<Player> owner = boost::dynamic_pointer_cast<Player>(mCat->getOwner());
    if (owner == NULL || mCat->isSitting() || !owner->isSleeping() || owner->mBedPosition == NULL)
        return boost::shared_ptr<Player>();
    return owner;
}

bool PetSleepWithOwnerGoal::canUse()
{
    if (!mCat->isTame())
        return false;

    boost::shared_ptr<Player> owner = getSleepingOwner();
    if (owner == NULL)
        return false;
    if (std::fabs(owner->mY - mCat->mY) > static_cast<double>(mVerticalSearchStart))
        return false;

    if (mNextStartTick > 0)
    {
        --mNextStartTick;
        return false;
    }
    mNextStartTick = GetNextStartTick(mCat);

    BlockPos bedPos = *owner->mBedPosition;
    const BlockState* state = mCat->mLevel->getBlockState(bedPos);
    if (state->getBlock() != Blocks::bed)
        return false;

    boost::shared_ptr<BedBlockEntity> bed = boost::dynamic_pointer_cast<BedBlockEntity>(
        mCat->mLevel->getBlockEntity(bedPos));
    if (bed != NULL && !bed->claimPet(mCat->getId()))
        return false;

    if (state->getValue(BedBlock::PART) == &gBedHead)
        bedPos = bedPos.relative(state->getValue(HorizontalDirectionalBlock::FACING_PROPERTY)->getOpposite());
    if (!isValidTarget(mCat->mLevel, bedPos))
        return false;

    mBlockPos = bedPos;
    mOwner = owner;
    return true;
}

bool PetSleepWithOwnerGoal::canContinueToUse()
{
    boost::shared_ptr<Player> owner = mOwner.lock();
    if (owner == NULL || mCat->isSitting() || !owner->isSleeping())
        return false;
    return MoveToBlockGoal::canContinueToUse();
}

void PetSleepWithOwnerGoal::start()
{
    MoveToBlockGoal::start();
    mOnBedTicks = ON_BED_TICKS;
}

void PetSleepWithOwnerGoal::stop()
{
    Goal::stop();
    mCat->setLying(false);
}

void PetSleepWithOwnerGoal::tick()
{
    MoveToBlockGoal::tick();

    boost::shared_ptr<Player> owner = mOwner.lock();
    if (owner == NULL || !isReachedTarget())
        return;

    if (mOnBedTicks > ON_BED_TICKS / 4)
    {
        --mOnBedTicks;
        mCat->mXd *= 0.5;
        mCat->mYd *= 0.5;
        mCat->mZd *= 0.5;
        float angle = (std::atan2((float)mBlockPos.z - (float)mCat->mZ, (float)mBlockPos.x - (float)mCat->mX) - 90.0f)
                      * Mth::RAD_TO_DEG;
        float headDelta = Mth::wrapDegrees(angle - mCat->mYHeadRot);
        mCat->mYHeadRot += headDelta > 30.0f ? 30.0f : (headDelta < -30.0f ? -30.0f : headDelta);
        float bodyDelta = Mth::wrapDegrees(angle - mCat->mYBodyRot);
        mCat->mYBodyRot += bodyDelta > 30.0f ? 30.0f : (bodyDelta < -30.0f ? -30.0f : bodyDelta);
        return;
    }

    if (mOnBedTicks > 0)
    {
        --mOnBedTicks;
        return;
    }

    if (!mCat->isLying())
        mCat->setLying(true);
}

int PetSleepWithOwnerGoal::GetNextStartTick(PathfinderMob*)
{
    return 0;
}

bool PetSleepWithOwnerGoal::isValidTarget(Level* level, const BlockPos& pos)
{
    return level->getBlockState(pos)->getBlock() == Blocks::bed;
}
