#ifndef GAME_ENTITY_AI_EXPLOREOUTSKIRTSGOAL_HPP
#define GAME_ENTITY_AI_EXPLOREOUTSKIRTSGOAL_HPP

#include <string>

#include "game/entity/ai/Goal.hpp"

class Mob;

class ExploreOutskirtsGoal : public Goal
{
public:
    ExploreOutskirtsGoal(Mob* mob, int maxWaitTicks, float speedModifier, float exploreDistance);
    virtual ~ExploreOutskirtsGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"ExploreOutskirts"; }

private:
    Mob* mMob;
    float mSpeedModifier;
    float mExploreDistance;
    unsigned long long mMaxWaitTicks;
    unsigned long long mMaxTravelTicks;
    unsigned long long mTimer;
    unsigned long long mWaitTicks;
    unsigned long long mTravelTicks;
    bool mTravelling;
    bool mFailed;
    double mTargetX;
    double mTargetY;
    double mTargetZ;
};

#endif
