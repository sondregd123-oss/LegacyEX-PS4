#ifndef GAME_ENTITY_AI_BASEMOVETOGOAL_HPP
#define GAME_ENTITY_AI_BASEMOVETOGOAL_HPP

#include <string>

#include "game/entity/ai/Goal.hpp"
#include "game/world/block/BlockPos.hpp"

class Level;
class Mob;

class BaseMoveToGoal : public Goal
{
public:
    BaseMoveToGoal(Mob* mob, double speedModifier, float timeoutCooldown, double goalRadius, int maxStayTicks,
                   int maxTryTicks);
    virtual ~BaseMoveToGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();

    virtual bool isValidTarget(Level* level, const BlockPos& pos) = 0;
    virtual int nextStartTick(Mob* mob);
    virtual void moveMobToBlock() = 0;
    virtual BlockPos getMoveToTarget();
    virtual int getRepathTime();

    bool hasReachedTarget();

protected:
    void setStartTickBase(int ticks);

    Mob* mMob;
    int mTryTicks;
    int mNextStartTick;
    int mMaxTryTicks;
    int mStayTicks;
    int mMaxStayTicks;
    bool mReachedTarget;
    bool mPathFailed;
    double mSpeedModifier;
    double mGoalRadiusSq;
    long long mCooldownTicks;
    long long mCooldownLimit;
    BlockPos mStartPos;
    BlockPos mTargetPos;
    int mStartTickBase;
};

#endif
