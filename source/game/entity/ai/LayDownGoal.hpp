#ifndef GAME_ENTITY_AI_LAYDOWNGOAL_HPP
#define GAME_ENTITY_AI_LAYDOWNGOAL_HPP

#include "game/entity/ai/Goal.hpp"

class Mob;

class LayDownGoal : public Goal
{
public:
    LayDownGoal(Mob* mob, int interval, int endInterval);
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual std::wstring getName();

private:
    Mob* mMob;
    int mInterval;
    int mEndInterval;
};

#endif
