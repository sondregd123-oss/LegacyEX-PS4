#ifndef GAME_ENTITY_AI_ROLLGOAL_HPP
#define GAME_ENTITY_AI_ROLLGOAL_HPP

#include "game/entity/ai/Goal.hpp"

class Panda;

class RollGoal : public Goal
{
public:
    RollGoal(Panda* panda, float probability);
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual bool canInterrupt();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName();

private:
    Panda* mPanda;
    double mRollXd;
    double mRollZd;
    float mProbability;
};

#endif
