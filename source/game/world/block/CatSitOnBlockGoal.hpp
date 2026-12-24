#ifndef GAME_WORLD_BLOCK_CATSITONBLOCKGOAL_HPP
#define GAME_WORLD_BLOCK_CATSITONBLOCKGOAL_HPP

#include <string>

#include "game/world/block/MoveToBlockGoal.hpp"

class BlockPos;
class Cat;
class Level;

class CatSitOnBlockGoal : public MoveToBlockGoal
{
public:
    CatSitOnBlockGoal(Cat* cat, double speedModifier);
    virtual ~CatSitOnBlockGoal();

    virtual bool canUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual bool isValidTarget(Level* level, const BlockPos& pos);
    virtual std::wstring getName() { return L"CatSitOnBlock"; }

private:
    Cat* mCat;
};

#endif
