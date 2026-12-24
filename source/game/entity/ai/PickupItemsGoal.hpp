#ifndef GAME_ENTITY_AI_PICKUPITEMSGOAL_HPP
#define GAME_ENTITY_AI_PICKUPITEMSGOAL_HPP

#include <string>

#include <boost/weak_ptr.hpp>

#include "game/entity/ai/Goal.hpp"

class ItemEntity;
class Mob;
class Path;

class PickupItemsGoal : public Goal
{
public:
    PickupItemsGoal(Mob* mob, bool trackTarget, int searchRange, float speedModifier, double goalRadius);
    virtual ~PickupItemsGoal();

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"PickUpItems"; }

private:
    Mob* mMob;
    boost::weak_ptr<ItemEntity> mTarget;
    int mSearchRange;
    float mSpeedModifier;
    bool mTrackTarget;
    Path* mPath;
    double mGoalRadiusSq;
    int mRepathTimer;
};

#endif
