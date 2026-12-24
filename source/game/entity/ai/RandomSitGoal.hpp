#ifndef GAME_ENTITY_AI_RANDOMSITGOAL_HPP
#define GAME_ENTITY_AI_RANDOMSITGOAL_HPP

#include "game/entity/ai/Goal.hpp"

class Mob;

class RandomSitGoal : public Goal
{
public:
    RandomSitGoal(Mob* mob, float startChance, float stopChance, int startDelaySeconds, int endDelaySeconds);
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual std::wstring getName();

private:
    Mob* mMob;
    float mStartChance;
    float mStopChance;
    int mNextStartTick;
    int mStartDelay;
    int mEndDelay;
    int mEndTick;
};

#endif
