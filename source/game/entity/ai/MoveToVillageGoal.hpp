#ifndef GAME_ENTITY_AI_MOVETOVILLAGEGOAL_HPP
#define GAME_ENTITY_AI_MOVETOVILLAGEGOAL_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/entity/ai/BaseMoveToGoal.hpp"

class VillageDwelling;

class MoveToVillageGoal : public BaseMoveToGoal
{
public:
    MoveToVillageGoal(Mob* mob, float speedModifier, float goalRadius, int cooldownTime, int unknown, int searchRange);
    virtual ~MoveToVillageGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void tick();
    virtual std::wstring getName() { return L"MoveToVillage"; }

    virtual bool isValidTarget(Level* level, const BlockPos& pos);
    virtual void moveMobToBlock();

private:
    boost::shared_ptr<VillageDwelling> getVillage();
    bool isNearPathEnd(float radius);

    int mCooldownTime;
    int mUnknown;
    int mSearchRange;
    bool mReachedVillage;
};

#endif
