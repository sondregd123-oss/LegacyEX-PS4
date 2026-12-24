#ifndef GAME_ENTITY_AI_DELAYEDATTACKGOAL_HPP
#define GAME_ENTITY_AI_DELAYEDATTACKGOAL_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/entity/ai/MeleeAttackGoal.hpp"

class LivingEntity;
class SoundEvent;

class DelayedAttackGoal : public MeleeAttackGoal
{
public:
    DelayedAttackGoal(PathfinderMob* mob, double speedModifier, bool followingTargetEvenIfNotSeen,
                      float viewAngle, int attackDuration, int hitDelay, int attackFlag,
                      const SoundEvent* attackSound);

    virtual bool canContinueToUse();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"DelayedAttack"; }

private:
    void tickPathing(boost::shared_ptr<LivingEntity> target);
    void tickAttack(boost::shared_ptr<LivingEntity> target);
    void tryStartAttack(boost::shared_ptr<LivingEntity> target);
    bool isWithinViewAngle(boost::shared_ptr<LivingEntity> target);

    int mAttackDuration;
    int mHitDelay;
    int mAttackFlag;
    int mAttackTicks;
    const SoundEvent* mAttackSound;
    float mViewAngle;
};

#endif
