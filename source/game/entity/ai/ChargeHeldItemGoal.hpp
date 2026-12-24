#ifndef GAME_ENTITY_AI_CHARGEHELDITEMGOAL_HPP
#define GAME_ENTITY_AI_CHARGEHELDITEMGOAL_HPP

#include <vector>

#include "game/entity/ai/Goal.hpp"
#include "game/item/not_null_ptr.hpp"

class ItemInstance;
class Mob;

class ChargeHeldItemGoal : public Goal
{
public:
    ChargeHeldItemGoal(Mob* mob, const std::vector<not_null_ptr<ItemInstance> >& items);
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName();

private:
    bool isHoldingCrossbow();

    Mob* mMob;
    int mTicks;
    std::vector<not_null_ptr<ItemInstance> > mItems;
};

#endif
