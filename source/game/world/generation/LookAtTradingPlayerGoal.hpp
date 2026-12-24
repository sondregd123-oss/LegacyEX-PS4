#ifndef GAME_WORLD_GENERATION_LOOKATTRADINGPLAYERGOAL_HPP
#define GAME_WORLD_GENERATION_LOOKATTRADINGPLAYERGOAL_HPP

#include "game/world/generation/LookAtPlayerGoal.hpp"

class Villager;
class WanderingTrader;

class LookAtTradingPlayerGoal : public LookAtPlayerGoal
{
public:
    LookAtTradingPlayerGoal(Villager* villager);
    LookAtTradingPlayerGoal(WanderingTrader* trader);
    virtual ~LookAtTradingPlayerGoal() {}
    virtual bool canUse();
#ifdef MINECRAFT_PC
    virtual void stop();
#endif
    virtual std::wstring getName() { return L"LookAtTradingPlayer"; }

private:
    Villager* mVillager;
    WanderingTrader* mTrader;
};

#endif
