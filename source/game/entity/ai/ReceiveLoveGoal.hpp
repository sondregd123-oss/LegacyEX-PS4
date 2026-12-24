#ifndef GAME_ENTITY_AI_RECEIVELOVEGOAL_HPP
#define GAME_ENTITY_AI_RECEIVELOVEGOAL_HPP

#include <string>

#include "game/entity/ai/Goal.hpp"

class Villager;

class ReceiveLoveGoal : public Goal
{
public:
    ReceiveLoveGoal(Villager* villager);
    virtual ~ReceiveLoveGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void tick();
    virtual std::wstring getName() { return L"ReceiveLove"; }

private:
    Villager* mVillager;
};

#endif
