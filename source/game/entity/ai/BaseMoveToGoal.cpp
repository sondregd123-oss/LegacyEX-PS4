#include "game/entity/ai/BaseMoveToGoal.hpp"

#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"

BaseMoveToGoal::BaseMoveToGoal(Mob* mob, double speedModifier, float timeoutCooldown, double goalRadius,
                               int maxStayTicks, int maxTryTicks)
    : mMob(mob),
      mTryTicks(0),
      mNextStartTick(0),
      mMaxTryTicks(maxTryTicks),
      mStayTicks(0),
      mMaxStayTicks(maxStayTicks),
      mReachedTarget(false),
      mPathFailed(false),
      mSpeedModifier(speedModifier),
      mGoalRadiusSq(goalRadius * goalRadius),
      mCooldownTicks(static_cast<long long>(timeoutCooldown * 20.0f)),
      mCooldownLimit(static_cast<long long>(timeoutCooldown * 20.0f)),
      mStartPos(0, 0, 0),
      mTargetPos(0, 0, 0),
      mStartTickBase(200)
{
    setRequiredControlFlags(5);
}

bool BaseMoveToGoal::canUse()
{
    if (mPathFailed && mCooldownTicks < mCooldownLimit)
    {
        ++mCooldownTicks;
        return false;
    }
    mPathFailed = false;
    if (mMob->getNavigation() == NULL)
        return false;
    if (mNextStartTick > 0)
    {
        --mNextStartTick;
        return false;
    }
    mNextStartTick = nextStartTick(mMob);
    return true;
}

bool BaseMoveToGoal::canContinueToUse()
{
    if (mPathFailed || mStayTicks > mMaxStayTicks || mTryTicks > mMaxTryTicks)
        return false;
    return isValidTarget(mMob->mLevel, mTargetPos);
}

void BaseMoveToGoal::start()
{
    moveMobToBlock();
    mStartPos = BlockPos(mMob);
    mTryTicks = 0;
    mStayTicks = 0;
    mCooldownTicks = 0;
    mPathFailed = false;
}

void BaseMoveToGoal::stop()
{
    PathNavigation* navigation = mMob->getNavigation();
    if (navigation != NULL)
        navigation->stop();
    mCooldownTicks = 0;
    mStartPos = BlockPos(0, 0, 0);
    mTryTicks = 0;
}

void BaseMoveToGoal::tick()
{
    BlockPos target = getMoveToTarget();
    double xd = static_cast<double>(target.x) + 0.5 - mMob->mX;
    double yd = static_cast<double>(target.y) + 0.5 - mMob->mY;
    double zd = static_cast<double>(target.z) + 0.5 - mMob->mZ;
    if (xd * xd + yd * yd + zd * zd <= mGoalRadiusSq)
    {
        mReachedTarget = true;
        ++mStayTicks;
        return;
    }
    mReachedTarget = false;
    ++mTryTicks;
    PathNavigation* navigation = mMob->getNavigation();
    if (navigation->isDone() || mTryTicks % getRepathTime() == 0)
    {
        moveMobToBlock();
        mPathFailed = false;
    }
}

int BaseMoveToGoal::nextStartTick(Mob* mob)
{
    return mStartTickBase + mob->mLevel->mRandom->nextInt(mStartTickBase);
}

BlockPos BaseMoveToGoal::getMoveToTarget()
{
    return BlockPos(mTargetPos.x, mTargetPos.y + 1, mTargetPos.z);
}

int BaseMoveToGoal::getRepathTime()
{
    return 100;
}

bool BaseMoveToGoal::hasReachedTarget()
{
    return mReachedTarget;
}

void BaseMoveToGoal::setStartTickBase(int ticks)
{
    mStartTickBase = ticks;
}
