#include "game/entity/ai/DelayedAttackGoal.hpp"

#include <algorithm>
#include <math.h>

#include "game/core/HitResult.hpp"
#include "game/core/Mth.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/core/Sensing.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/mob/PathfinderMob.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"

DelayedAttackGoal::DelayedAttackGoal(PathfinderMob* mob, double speedModifier, bool followingTargetEvenIfNotSeen,
                                     float viewAngle, int attackDuration, int hitDelay, int attackFlag,
                                     const SoundEvent* attackSound)
    : MeleeAttackGoal(mob, speedModifier, followingTargetEvenIfNotSeen),
      mAttackDuration(attackDuration),
      mHitDelay(hitDelay),
      mAttackFlag(attackFlag),
      mAttackTicks(attackDuration),
      mAttackSound(attackSound),
      mViewAngle(viewAngle)
{
    mTicksUntilNextAttack = attackDuration;
}

bool DelayedAttackGoal::canContinueToUse()
{
    if (mMob->getSharedFlag(mAttackFlag) && mTicksUntilNextAttack > 0 && mTicksUntilNextAttack < mAttackDuration)
        return true;
    return MeleeAttackGoal::canContinueToUse();
}

void DelayedAttackGoal::stop()
{
    mMob->setSharedFlag(mAttackFlag, false);
    mTicksUntilNextAttack = mAttackDuration;
    mAttackTicks = mAttackDuration;
    MeleeAttackGoal::stop();
}

void DelayedAttackGoal::tick()
{
    boost::shared_ptr<LivingEntity> target = mMob->getTarget();
    if (target != NULL)
    {
        tickPathing(target);
        if (mAttackTicks++ >= mAttackDuration)
            tickAttack(target);
        return;
    }

    if (!mMob->getSharedFlag(mAttackFlag) || mTicksUntilNextAttack < 0 || mTicksUntilNextAttack >= mAttackDuration)
        return;
    if (mTicksUntilNextAttack <= 0)
    {
        mTicksUntilNextAttack = mAttackDuration;
        mMob->setSharedFlag(mAttackFlag, false);
        mAttackTicks = 0;
    }
    else
    {
        mTicksUntilNextAttack = std::max(mTicksUntilNextAttack - 1, 0);
    }
}

void DelayedAttackGoal::tickPathing(boost::shared_ptr<LivingEntity> target)
{
    mMob->getLookControl()->setLookAt(target, 30.0f, 30.0f);
    --mTicksUntilNextPathRecalculation;

    bool canSeeTarget = mFollowingTargetEvenIfNotSeen || mMob->getSensing()->canSee(target);
    if (!canSeeTarget || mMob->isPassenger() || mTicksUntilNextPathRecalculation > 0)
        return;
    if (!(mTargetX == 0.0 && mTargetY == 0.0 && mTargetZ == 0.0)
        && target->distanceToSqr(mTargetX, mTargetY, mTargetZ) < 1.0 && mMob->getRandom()->nextFloat() >= 0.05f)
        return;

    mTargetX = target->mX;
    mTargetY = target->mBoundingBox->mMinY;
    mTargetZ = target->mZ;

    float distance = static_cast<float>(mMob->distanceToSqr(target->mX, target->mY, target->mZ));
    mTicksUntilNextPathRecalculation = 4 + mMob->getRandom()->nextInt(7);
    if (distance > 1024.0f)
        mTicksUntilNextPathRecalculation += 10;
    else if (distance > 256.0f)
        mTicksUntilNextPathRecalculation += 5;

    if (mTicksUntilNextAttack != 0 && mTicksUntilNextAttack != mAttackDuration && mAttackTicks <= mAttackDuration)
        return;
    if (!mMob->getNavigation()->moveTo(target, mSpeedModifier))
        mTicksUntilNextPathRecalculation += 15;
}

void DelayedAttackGoal::tickAttack(boost::shared_ptr<LivingEntity> target)
{
    if (mMob->getSharedFlag(mAttackFlag))
    {
        if (mTicksUntilNextAttack == mAttackDuration - mHitDelay)
            mMob->doHurtTarget(target);
        if (mTicksUntilNextAttack > 0)
        {
            mTicksUntilNextAttack = std::max(mTicksUntilNextAttack - 1, 0);
        }
        else
        {
            mTicksUntilNextAttack = mAttackDuration;
            mMob->setSharedFlag(mAttackFlag, false);
            mAttackTicks = 0;
        }
    }
    tryStartAttack(target);
}

void DelayedAttackGoal::tryStartAttack(boost::shared_ptr<LivingEntity> target)
{
    float distance = static_cast<float>(mMob->distanceToSqr(target->mX, target->mY, target->mZ));
    float reach = static_cast<float>(getAttackReachSqr(target));
    bool attacking = mMob->getSharedFlag(mAttackFlag);

    HitResult* hit = mMob->mLevel->clip(mMob->getPos(0.0f), target->getPos(0.0f), false, true, false, false, NULL,
                                        false);
    bool clearLine = hit == NULL || hit->mType == HitResult::MISS;
    delete hit;

    if (reach < distance || !clearLine)
        return;
    if (!isWithinViewAngle(target) || attacking)
        return;
    if (mTicksUntilNextAttack != mAttackDuration && mAttackTicks <= mAttackDuration)
        return;

    if (mAttackSound != NULL)
        mMob->playSound(mAttackSound, 1.0f, 1.0f);
    mMob->setSharedFlag(mAttackFlag, true);
    mMob->getNavigation()->stop();
}

bool DelayedAttackGoal::isWithinViewAngle(boost::shared_ptr<LivingEntity> target)
{
    Vec3* view = mMob->getViewVector(0.0f);
    Vec3* from = mMob->getPos(0.0f);
    if (mMob->isPassenger())
        from->y += static_cast<float>(mMob->getRidingHeight());
    Vec3* direction = from->vectorTo(target->getPos(0.0f))->normalize();
    float angle = static_cast<float>(acos(view->dot(direction))) * Mth::RAD_TO_DEG;
    return mViewAngle > angle;
}
