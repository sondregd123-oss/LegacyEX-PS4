#include "game/entity/ai/SleepGoal.hpp"

#include <cmath>

#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/core/Mth.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BedBlock.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/world/generation/VillageManager.hpp"
#include "game/world/generation/Villager.hpp"

extern BedBlock::Part& gBedHead;

SleepGoal::SleepGoal(Mob* mob, double speedModifier, float sleepColliderHeight, float sleepColliderWidth,
                     float sleepYOffset, float timeoutCooldown)
    : MoveToPOIGoal(mob, speedModifier, POIInstance::TYPE_BED, timeoutCooldown),
      mBedPos(0, 0, 0),
      mSleepX(0.0),
      mSleepY(0.0),
      mSleepZ(0.0),
      mWakeX(0.0),
      mWakeY(0.0),
      mWakeZ(0.0),
      mSleepYRot(0.0f),
      mSleepYOffset(sleepYOffset),
      mSleepColliderHeight(sleepColliderHeight),
      mSleepColliderWidth(sleepColliderWidth),
      mWakeWidth(mob->mBbWidth),
      mWakeHeight(mob->mBbHeight),
      mCooldown(0),
      mCooldownTimer(0),
      mTimedOut(false),
      mInterrupted(false)
{
    setRequiredControlFlags(7);
}

bool SleepGoal::canUse()
{
    if (!MoveToPOIGoal::canUse())
        return false;
    boost::shared_ptr<POIInstance> poi = getPOI(POIInstance::TYPE_BED);
    if (poi == NULL)
        return false;
    if (mTimedOut)
    {
        if (++mCooldownTimer <= mCooldown)
            return false;
        mTimedOut = false;
    }

    mBedPos = poi->mPos;
    const BlockState* state = mMob->mLevel->getBlockState(mBedPos);
    if (!state->hasProperty(HorizontalDirectionalBlock::FACING))
        return false;
    const Direction* facing = state->getValue(HorizontalDirectionalBlock::FACING);
    double xOffset = 0.0;
    double zOffset = 0.0;
    float xAdd = 0.5f;
    float zAdd = 0.5f;
    switch (facing->get3DDataValue())
    {
    case 2:
        zOffset = 1.0;
        zAdd = 0.125f;
        mSleepYRot = 0.0f;
        break;
    case 3:
        zOffset = -1.0;
        zAdd = 0.875f;
        mSleepYRot = 180.0f;
        break;
    case 4:
        xOffset = 1.0;
        xAdd = 0.125f;
        mSleepYRot = 270.0f;
        break;
    case 5:
        xOffset = -1.0;
        xAdd = 0.875f;
        mSleepYRot = 90.0f;
        break;
    default:
        mSleepYRot = 0.0f;
        break;
    }
    mSleepX = static_cast<double>(static_cast<float>(mBedPos.x) + xAdd) + xOffset;
    mSleepY = static_cast<double>(static_cast<float>(mBedPos.y) + mSleepYOffset);
    mSleepZ = static_cast<double>(static_cast<float>(mBedPos.z) + zAdd) + zOffset;
    return true;
}

bool SleepGoal::canContinueToUse()
{
    bool valid = mReachedTarget ? isValidTarget(mMob->mLevel, mTargetPos) : BaseMoveToGoal::canContinueToUse();
    mInterrupted = !valid || mMob->getSharedFlag(Entity::FLAG_WOKEN);
    return !mInterrupted;
}

void SleepGoal::start()
{
    BaseMoveToGoal::start();
    MoveToPOIGoal::moveMobToBlock();
}

void SleepGoal::stop()
{
    wakeUp();
    mCooldownTimer = 0;
    mInterrupted = false;
    mMob->setSharedFlag(Entity::FLAG_WOKEN, false);
    MoveToPOIGoal::stop();
}

void SleepGoal::tick()
{
    MoveToPOIGoal::tick();
    if (!isSleeping())
    {
        PathNavigation* navigation = mMob->getNavigation();
        if (navigation == NULL || !navigation->isDone() || !hasReachedTarget())
            return;
        setSleeping(true);
        mMob->Entity::setSize(mSleepColliderWidth, mSleepColliderHeight);
        mMob->mXd = 0.0;
        mMob->mYd = 0.0;
        mMob->mZd = 0.0;
        navigation = mMob->getNavigation();
        if (navigation != NULL)
            navigation->stop();
    }
    mMob->setPos(mSleepX, mSleepY, mSleepZ);
    mMob->mYBodyRot = mSleepYRot;
    mMob->mYBodyRotO = mSleepYRot;
    mMob->mYHeadRot = mSleepYRot;
    mMob->mYHeadRotO = mSleepYRot;
    mMob->mYRotO = mSleepYRot;
    mMob->mYRot = mSleepYRot;
}

int SleepGoal::getRepathTime()
{
    return 70;
}

void SleepGoal::wakeUp()
{
    mMob->Entity::setSize(mWakeWidth, mWakeHeight);
    if (!isSleeping())
        return;
    if (!mInterrupted && mMob->mHurtTime == 0)
    {
        float maxHealth = mMob->getMaxHealth();
        mMob->heal(Mth::clamp(maxHealth - mMob->getHealth(), 0.0f, maxHealth));
    }
    findWakePos();
    mMob->moveTo(mWakeX, mWakeY, mWakeZ, mMob->mYRot, mMob->mXRot);
    mTimedOut = true;
    setSleeping(false);
}

void SleepGoal::findWakePos()
{
    mWakeX = mSleepX;
    mWakeY = mSleepY;
    mWakeZ = mSleepZ;

    int height = static_cast<int>(mWakeHeight);
    if (mWakeHeight > static_cast<float>(height))
        ++height;

    Level* level = mMob->mLevel;
    const BlockState* state = level->getBlockState(mBedPos);
    if (dynamic_cast<BedBlock*>(state->getBlock()) == NULL)
        return;
    const Direction* facing = state->getValue(HorizontalDirectionalBlock::FACING);
    bool head = state->getValue(BedBlock::PART) == &gBedHead;
    BlockPos other = head ? mBedPos.relative(facing->getOpposite()) : mBedPos.relative(facing);

    double dirX = static_cast<double>(other.x - mBedPos.x);
    double dirY = static_cast<double>(other.y - mBedPos.y);
    double dirZ = static_cast<double>(other.z - mBedPos.z);
    double length = std::sqrt(dirX * dirX + dirY * dirY + dirZ * dirZ);
    if (length < 1.0E-4)
    {
        dirX = 0.0;
        dirY = 0.0;
        dirZ = 0.0;
    }
    else
    {
        dirX /= length;
        dirY /= length;
        dirZ /= length;
    }

    BlockPos past(dirX + other.x, dirY + other.y, dirZ + other.z);
    if (canStandAt(past, height))
    {
        mWakeX = past.x + 0.5;
        mWakeY = past.y + 0.5;
        mWakeZ = past.z + 0.5;
        return;
    }

    BlockPos sideA(dirZ, dirY, -dirX);
    BlockPos sideB(-dirZ, -dirY, dirX);
    for (int i = 0; i < 4; ++i)
    {
        dirX *= static_cast<double>(i);
        dirY *= static_cast<double>(i);
        dirZ *= static_cast<double>(i);
        BlockPos base(past.x - dirX, past.y - dirY, past.z - dirZ);
        BlockPos tries[2] = {base.offset(sideB.x, sideB.y, sideB.z), base.offset(sideA.x, sideA.y, sideA.z)};
        for (int j = 0; j < 2; ++j)
        {
            if (canStandAt(tries[j], height))
            {
                mWakeX = tries[j].x + 0.5;
                mWakeY = tries[j].y + 0.5;
                mWakeZ = tries[j].z + 0.5;
                return;
            }
        }
    }

    BlockPos last(mBedPos.x - dirX, mBedPos.y - dirY, mBedPos.z - dirZ);
    if (canStandAt(last, height))
    {
        mWakeX = last.x + 0.5;
        mWakeY = last.y + 0.5;
        mWakeZ = last.z + 0.5;
    }
}

bool SleepGoal::canStandAt(const BlockPos& pos, int height)
{
    Level* level = mMob->mLevel;
    if (!level->getBlockState(pos.below())->isSolidBlockingBlock())
        return false;
    for (int i = 0; i < height; ++i)
    {
        if (level->getBlockState(pos.above(i))->getBlock() != Blocks::air)
            return false;
    }
    return true;
}

bool SleepGoal::isSleeping()
{
    return mMob->isSleeping();
}

void SleepGoal::setSleeping(bool sleeping)
{
    if (mMob->GetType() == EntityType::VILLAGER)
        static_cast<Villager*>(mMob)->setSleeping(sleeping);
}
