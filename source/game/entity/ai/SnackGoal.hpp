#ifndef GAME_ENTITY_AI_SNACKGOAL_HPP
#define GAME_ENTITY_AI_SNACKGOAL_HPP

#include <boost/weak_ptr.hpp>

#include "game/entity/ai/Goal.hpp"

class Entity;
class Item;
class Panda;
class Path;
class Random;

class SnackGoal : public Goal
{
public:
    SnackGoal(Panda* panda, Item** items, unsigned int itemCount, float cooldownSeconds, float minCooldownSeconds,
              float stopChance);
    virtual ~SnackGoal();
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName();

private:
    bool isSnack(Item* item);

    Panda* mPanda;
    Random* mRandom;
    Item** mItems;
    unsigned int mItemCount;
    int mNextSnackTick;
    int mCooldown;
    int mMinCooldown;
    float mStopChance;
    boost::weak_ptr<Entity> mTarget;
    Path* mPath;
};

#endif
