#ifndef GAME_ENTITY_AI_SCAREDGOAL_HPP
#define GAME_ENTITY_AI_SCAREDGOAL_HPP

#include "game/entity/ai/Goal.hpp"

class Mob;

class ScaredGoal : public Goal
{
public:
    ScaredGoal(Mob* mob, int soundInterval);
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName();

private:
    Mob* mMob;
    int mSoundInterval;
};

#endif
