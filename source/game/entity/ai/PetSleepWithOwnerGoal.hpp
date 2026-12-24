#ifndef GAME_ENTITY_AI_PETSLEEPWITHOWNERGOAL_HPP
#define GAME_ENTITY_AI_PETSLEEPWITHOWNERGOAL_HPP

#include <string>
#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

#include "game/world/block/MoveToBlockGoal.hpp"

class BlockPos;
class Cat;
class Level;
class PathfinderMob;
class Player;

class PetSleepWithOwnerGoal : public MoveToBlockGoal
{
public:
    PetSleepWithOwnerGoal(Cat* cat);
    virtual ~PetSleepWithOwnerGoal();

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual int GetNextStartTick(PathfinderMob* mob);
    virtual bool isValidTarget(Level* level, const BlockPos& pos);
    virtual std::wstring getName() { return L"PetSleepWithOwner"; }

private:
    boost::shared_ptr<Player> getSleepingOwner();

    Cat* mCat;
    boost::weak_ptr<Player> mOwner;
    int mOnBedTicks;
};

#endif
