#ifndef GAME_ENTITY_AI_DROPITEMFORGOAL_HPP
#define GAME_ENTITY_AI_DROPITEMFORGOAL_HPP

#include <string>

#include <boost/weak_ptr.hpp>

#include "game/entity/ai/BaseMoveToGoal.hpp"

class Entity;
class PathfinderMob;
class ResourceLocation;

class DropItemForGoal : public BaseMoveToGoal
{
public:
    DropItemForGoal(PathfinderMob* mob, double speedModifier, double goalRadius, int searchRange, int searchHeight,
                    float dropChance, float timeStart, float timeEnd, float targetDistance, float targetRange,
                    unsigned long long targetType, ResourceLocation* lootTable);
    virtual ~DropItemForGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"DropItemFor"; }

    virtual bool isValidTarget(Level* level, const BlockPos& pos);
    virtual void moveMobToBlock();

    bool isFinished();

private:
    bool findTargetBlock();
    bool tryMoveToBlock(const BlockPos& pos);
    void dropItems();

    PathfinderMob* mPathfinderMob;
    boost::weak_ptr<Entity> mTarget;
    float mDropChance;
    ResourceLocation* mLootTable;
    float mTimeStart;
    float mTimeEnd;
    bool mDropped;
    unsigned long long mTargetType;
    float mTargetDistanceSqr;
    float mTargetRange;
    int mCooldown;
    int mSearchRange;
    int mSearchHeight;
    bool mFinished;
};

#endif
