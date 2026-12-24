#ifndef GAME_ENTITY_AI_MOUNTPATHINGGOAL_HPP
#define GAME_ENTITY_AI_MOUNTPATHINGGOAL_HPP

#include <string>

#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

#include "game/entity/ai/Goal.hpp"

class LivingEntity;
class Mob;

class MountPathingGoal : public Goal
{
public:
    MountPathingGoal(Mob* mob, float speedModifier, float targetDistance, bool trackTarget);
    virtual ~MountPathingGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"MountPathing"; }

    virtual float getAttackReachSqr();

private:
    boost::shared_ptr<LivingEntity> getRiderTarget();

    boost::weak_ptr<LivingEntity> mTarget;
    float mSpeedModifier;
    float mTargetDistanceSqr;
    bool mTrackTarget;
    int mTicksUntilNextPathRecalculation;
    Mob* mMob;
};

#endif
