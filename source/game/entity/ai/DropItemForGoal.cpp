#include "game/entity/ai/DropItemForGoal.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/core/EntityType.hpp"
#include "game/core/GenericStats.hpp"
#include "game/core/LootTable.hpp"
#include "game/core/LootTableContext.hpp"
#include "game/core/LootTables.hpp"
#include "game/core/Mth.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/PathfinderMob.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/generation/Player.hpp"

namespace
{
struct NearerTo
{
    double x;
    double y;
    double z;
    bool operator()(const boost::shared_ptr<Entity>& a, const boost::shared_ptr<Entity>& b) const
    {
        return a->distanceToSqr(x, y, z) < b->distanceToSqr(x, y, z);
    }
};
}

DropItemForGoal::DropItemForGoal(PathfinderMob* mob, double speedModifier, double goalRadius, int searchRange,
                                 int searchHeight, float dropChance, float timeStart, float timeEnd,
                                 float targetDistance, float targetRange, unsigned long long targetType,
                                 ResourceLocation* lootTable)
    : BaseMoveToGoal(mob, speedModifier, 8.0f, goalRadius, 1200, 1200),
      mPathfinderMob(mob),
      mDropChance(dropChance),
      mLootTable(lootTable),
      mTimeStart(timeStart),
      mTimeEnd(timeEnd),
      mDropped(false),
      mTargetType(targetType),
      mTargetDistanceSqr(targetDistance * targetDistance),
      mTargetRange(targetRange),
      mCooldown(0),
      mSearchRange(searchRange),
      mSearchHeight(searchHeight),
      mFinished(false)
{
}

bool DropItemForGoal::canUse()
{
    if (mCooldown > 0)
    {
        --mCooldown;
        return false;
    }
    return true;
}

bool DropItemForGoal::canContinueToUse()
{
    return mTarget.lock() != NULL && !mDropped;
}

void DropItemForGoal::start()
{
    mTarget.reset();
    mTargetPos = BlockPos(mMob);
    mCooldown = 5;
    if (mMob->getNavigation() == NULL)
        return;
    float time = mMob->mLevel->getTimeOfDay(1.0f);
    if (time < mTimeStart || time > mTimeEnd)
        return;

    AABB* box = mMob->mBoundingBox->grow(mTargetRange, mTargetRange, mTargetRange);
    std::vector<boost::shared_ptr<Entity> > entities;
    mMob->mLevel->getEntities(mMob->shared_from_this(), box, &entities);
    NearerTo nearer = {mMob->mX, mMob->mY, mMob->mZ};
    std::sort(entities.begin(), entities.end(), nearer);
    for (size_t i = 0; i < entities.size(); ++i)
    {
        unsigned long long type = entities[i]->GetType();
        bool matches = (mTargetType & 0x3f) == 0 ? eTYPE_DERIVED_FROM(mTargetType, type) : type == mTargetType;
        if (matches)
            mTarget = entities[i];
    }
    findTargetBlock();
    BaseMoveToGoal::start();
}

void DropItemForGoal::stop()
{
    mTarget.reset();
    mDropped = false;
    mFinished = true;
}

void DropItemForGoal::tick()
{
    BaseMoveToGoal::tick();
    double dx = mMob->mX - mTargetPos.x;
    double dy = mMob->mY - mTargetPos.y;
    double dz = mMob->mZ - mTargetPos.z;
    if (std::sqrt(dx * dx + dy * dy + dz * dz) > 2.0)
    {
        mMob->moveTo(static_cast<double>(mTargetPos.x), static_cast<double>(mTargetPos.y + 1),
                     static_cast<double>(mTargetPos.z) + 0.5, mMob->mYRot, 0.0f);
        mMob->getNavigation()->stop();
    }

    boost::shared_ptr<Entity> target = mTarget.lock();
    if (target != NULL && !mDropped && (hasReachedTarget() || mMob->getNavigation()->isDone()))
        dropItems();

    target = mTarget.lock();
    if (target != NULL)
        mMob->getLookControl()->setLookAt(target, 10.0f, static_cast<float>(mMob->getMaxHeadXRot()));
}

void DropItemForGoal::dropItems()
{
    mDropped = true;
    if (!(mDropChance > 0.0f) || mDropChance < Mth::nextFloat(mMob->getRandom(), 0.0f, 1.0f) || mLootTable == NULL)
        return;
    LootTable* lootTable = mMob->mLevel->getLootTables()->get(mLootTable);
    if (lootTable == NULL)
        return;
    boost::shared_ptr<Entity> self = mMob->shared_from_this();
    LootTableContext::Builder* builder =
        (new LootTableContext::Builder(static_cast<ServerLevel*>(mMob->mLevel)))->withLootedEntity(self);
    LootTableContext context = builder->build();
    std::vector<not_null_ptr<ItemInstance> >* items = lootTable->getRandomItems(mMob->getRandom(), context);
    for (std::vector<not_null_ptr<ItemInstance> >::iterator it = items->begin(); it != items->end(); ++it)
        mMob->spawnAtLocation(*it, 0.0f);
    delete items;
    delete builder;

    boost::shared_ptr<Entity> target = mTarget.lock();
    if (mMob->GetType() == EntityType::CAT && target != NULL && target->instanceof(EntityType::PLAYER))
        boost::static_pointer_cast<Player>(target)->awardStat(GenericStats::whereHaveYouBeen(),
                                                              GenericStats::param_noArgs());
}

bool DropItemForGoal::findTargetBlock()
{
    boost::shared_ptr<Entity> target = mTarget.lock();
    if (target == NULL)
        return false;
    BlockPos centre(target->getPos(0.0f));
    float best = 100000.0f;
    bool found = false;
    for (int y = 0; y <= mSearchHeight; y = y > 0 ? -y : 1 - y)
    {
        for (int range = 0; range < mSearchRange; ++range)
        {
            for (int x = 0; x <= range; x = x > 0 ? -x : 1 - x)
            {
                for (int z = x < range && x > -range ? range : 0; z <= range; z = z > 0 ? -z : 1 - z)
                {
                    BlockPos pos(centre.x + x, centre.y + y - 1, centre.z + z);
                    if (!mPathfinderMob->isWithinRestriction(pos) || !isValidTarget(mMob->mLevel, pos))
                        continue;
                    double distX = pos.x - centre.x;
                    double distY = pos.y - centre.y;
                    double distZ = pos.z - centre.z;
                    float score = std::fabs(mTargetDistanceSqr
                                            - static_cast<float>(distX * distX + distY * distY + distZ * distZ));
                    if (best > score && tryMoveToBlock(pos))
                    {
                        mTargetPos = pos;
                        best = score;
                        found = true;
                    }
                }
            }
        }
    }
    return found;
}

bool DropItemForGoal::tryMoveToBlock(const BlockPos& pos)
{
    return mMob->getNavigation()->moveTo(static_cast<double>(pos.x), static_cast<double>(pos.y + 1),
                                         static_cast<double>(pos.z), mSpeedModifier);
}

void DropItemForGoal::moveMobToBlock()
{
    tryMoveToBlock(mTargetPos);
}

bool DropItemForGoal::isValidTarget(Level* level, const BlockPos& pos)
{
    return level->isEmptyBlock(pos.above()) && level->getBlockState(pos)->isSolid();
}

bool DropItemForGoal::isFinished()
{
    return mFinished;
}
