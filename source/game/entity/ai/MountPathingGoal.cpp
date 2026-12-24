#include "game/entity/ai/MountPathingGoal.hpp"

#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/core/EntityType.hpp"
#include "game/core/Sensing.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"

MountPathingGoal::MountPathingGoal(Mob* mob, float speedModifier, float targetDistance, bool trackTarget)
    : mSpeedModifier(speedModifier),
      mTargetDistanceSqr(targetDistance * targetDistance),
      mTrackTarget(trackTarget),
      mTicksUntilNextPathRecalculation(0),
      mMob(mob)
{
    setRequiredControlFlags(3);
}

boost::shared_ptr<LivingEntity> MountPathingGoal::getRiderTarget()
{
    std::vector<boost::weak_ptr<Entity> >* passengers = mMob->getPassengers();
    if (passengers == NULL || passengers->empty())
        return boost::shared_ptr<LivingEntity>();
    boost::shared_ptr<Entity> rider = (*passengers)[0].lock();
    if (rider == NULL || !rider->instanceof(EntityType::MOB))
        return boost::shared_ptr<LivingEntity>();
    return boost::static_pointer_cast<Mob>(rider)->getTarget();
}

bool MountPathingGoal::canUse()
{
    if (mMob->getNavigation() == NULL)
        return false;
    boost::shared_ptr<LivingEntity> target = getRiderTarget();
    if (target == NULL)
        return false;
    mTarget = target;
    mTicksUntilNextPathRecalculation = mMob->mLevel->mRandom->nextInt(7) + 4;
    return mMob->getNavigation()->moveTo(target, mSpeedModifier);
}

bool MountPathingGoal::canContinueToUse()
{
    if (getRiderTarget() == NULL)
        return false;
    boost::shared_ptr<LivingEntity> target = mTarget.lock();
    if (target == NULL || !target->isAlive())
        return false;
    if (mTrackTarget)
        return true;
    return !mMob->getNavigation()->isDone();
}

void MountPathingGoal::start()
{
    mTicksUntilNextPathRecalculation = 0;
}

void MountPathingGoal::stop()
{
    mTarget.reset();
    mMob->getNavigation()->stop();
}

void MountPathingGoal::tick()
{
    boost::shared_ptr<LivingEntity> target = mTarget.lock();
    mMob->getLookControl()->setLookAt(target, 30.0f, 30.0f);
    if (!mTrackTarget && !mMob->getSensing()->canSee(target))
        return;

    --mTicksUntilNextPathRecalculation;
    if (mTicksUntilNextPathRecalculation > 0)
        return;
    mTicksUntilNextPathRecalculation = mMob->mLevel->mRandom->nextInt(7) + 4;
    float reach = getAttackReachSqr();
    double distance = mMob->distanceToSqr(target->mX, target->mY, target->mZ);
    if (reach <= distance)
        mMob->getNavigation()->moveTo(target, mSpeedModifier);
}

float MountPathingGoal::getAttackReachSqr()
{
    boost::shared_ptr<LivingEntity> target = mTarget.lock();
    float width = mMob->mBbWidth + mMob->mBbWidth;
    return width * width + target->mBbWidth + mTargetDistanceSqr;
}
