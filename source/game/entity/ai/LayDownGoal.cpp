#include "game/entity/ai/LayDownGoal.hpp"

#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"

LayDownGoal::LayDownGoal(Mob* mob, int interval, int endInterval)
    : mMob(mob), mInterval(interval), mEndInterval(endInterval)
{
    setRequiredControlFlags(3);
}

bool LayDownGoal::canUse()
{
    if (mMob->isInWater())
        return false;
    return mMob->mLevel->mRandom->nextInt(mInterval) == 0;
}

bool LayDownGoal::canContinueToUse()
{
    return mMob->mLevel->mRandom->nextInt(mEndInterval) != 0;
}

void LayDownGoal::start()
{
    mMob->getNavigation()->stop();
    mMob->setSharedFlag(Entity::FLAG_LAYING_DOWN, true);
}

void LayDownGoal::stop()
{
    mMob->setSharedFlag(Entity::FLAG_LAYING_DOWN, false);
}

std::wstring LayDownGoal::getName()
{
    return L"LayDownGoal";
}
