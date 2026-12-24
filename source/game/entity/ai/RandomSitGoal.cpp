#include "game/entity/ai/RandomSitGoal.hpp"

#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"

RandomSitGoal::RandomSitGoal(Mob* mob, float startChance, float stopChance, int startDelaySeconds,
                             int endDelaySeconds)
    : mMob(mob), mStartChance(startChance), mStopChance(stopChance), mNextStartTick(0), mEndTick(0)
{
    mStartDelay = startDelaySeconds * 20 > 0 ? startDelaySeconds * 20 : 1;
    mEndDelay = endDelaySeconds * 20;
    setRequiredControlFlags(5);
}

bool RandomSitGoal::canUse()
{
    if (mNextStartTick == 0)
        mNextStartTick = mStartDelay + mMob->mTickCount + mMob->mLevel->mRandom->nextInt(1000);

    if (mNextStartTick > mMob->mTickCount || mMob->isBaby() || mMob->getSharedFlag(Entity::FLAG_SITTING)
        || mMob->isInWater())
        return false;

    return mMob->mLevel->mRandom->nextFloat() >= mStartChance;
}

bool RandomSitGoal::canContinueToUse()
{
    if (mEndTick > mMob->mTickCount)
        return true;
    if (mMob->isInWater())
        return false;
    return mMob->mLevel->mRandom->nextFloat() >= mStopChance;
}

void RandomSitGoal::start()
{
    if (mMob->getSharedFlag(Entity::FLAG_TRANSITION_SITTING))
        mMob->setSharedFlag(Entity::FLAG_SITTING, false);
    mMob->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
    mEndTick = mEndDelay + mMob->mTickCount;
}

void RandomSitGoal::stop()
{
    mMob->setSharedFlag(Entity::FLAG_SITTING, true);
    mMob->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
    mNextStartTick = mStartDelay + mMob->mTickCount + mMob->mLevel->mRandom->nextInt(800);
}

std::wstring RandomSitGoal::getName()
{
    return L"RandomSitGoal";
}
