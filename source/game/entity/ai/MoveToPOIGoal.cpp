#include "game/entity/ai/MoveToPOIGoal.hpp"

#include "game/client/render/ParticleType.hpp"
#include "game/core/Node.hpp"
#include "game/core/Path.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/VillageManager.hpp"

MoveToPOIGoal::MoveToPOIGoal(Mob* mob, double speedModifier, int poiType, float timeoutCooldown)
    : BaseMoveToGoal(mob, speedModifier, timeoutCooldown, 1.5, 1200, 1200),
      mPOIType(poiType),
      mPOIBox(0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
      mUseAABB(false),
      mRejectPartialPaths(true),
      mPath(NULL)
{
    setStartTickBase(60);
}

MoveToPOIGoal::~MoveToPOIGoal()
{
    delete mPath;
}

bool MoveToPOIGoal::canUse()
{
    if (!BaseMoveToGoal::canUse() || mMob->getDweller() == NULL)
        return false;
    return findTarget(mPOIType);
}

void MoveToPOIGoal::stop()
{
    updateSkipCount();
    BaseMoveToGoal::stop();
    mUseAABB = false;
}

void MoveToPOIGoal::tick()
{
    if (!mUseAABB)
    {
        BaseMoveToGoal::tick();
        return;
    }
    if (touchesPOIBox(*mMob->getBoundingBox()))
    {
        mReachedTarget = true;
        ++mStayTicks;
        return;
    }
    mReachedTarget = false;
    ++mTryTicks;
    if (mTryTicks % getRepathTime() == 0)
    {
        moveMobToBlock();
        if (mMob->getNavigation() != NULL)
            mPathFailed = false;
    }
}

bool MoveToPOIGoal::isValidTarget(Level* level, const BlockPos& pos)
{
    return getPOI(mPOIType) != NULL;
}

void MoveToPOIGoal::moveMobToBlock()
{
    PathNavigation* navigation = mMob->getNavigation();
    if (navigation == NULL)
        return;
    if (mPath != NULL)
    {
        Path* path = mPath;
        mPath = NULL;
        navigation->moveTo(path, mSpeedModifier);
        return;
    }
    navigation->moveTo(static_cast<double>(mTargetPos.x), static_cast<double>(mTargetPos.y),
                       static_cast<double>(mTargetPos.z), mSpeedModifier);
}

BlockPos MoveToPOIGoal::getMoveToTarget()
{
    return mTargetPos;
}

bool MoveToPOIGoal::findTarget(int poiType)
{
    if (mMob->getNavigation() == NULL)
        return false;
    boost::shared_ptr<POIInstance> poi = getPOI(poiType);
    if (poi == NULL)
        return false;

    mTargetPos = poi->mPos;
    mGoalRadiusSq = static_cast<double>(poi->mRadius * poi->mRadius);
    mUseAABB = poi->mUseAABB;
    if (mUseAABB)
    {
        Level* level = mMob->mLevel;
        const BlockState* state = level->getBlockState(poi->mPos);
        const AABB* shape = state->getBlock()->getShape(state, level, poi->mPos);
        if (shape != NULL)
        {
            double x0 = shape->mMinX + poi->mPos.x;
            double y0 = shape->mMinY + poi->mPos.y;
            double z0 = shape->mMinZ + poi->mPos.z;
            double x1 = shape->mMaxX + poi->mPos.x;
            double y1 = shape->mMaxY + poi->mPos.y;
            double z1 = shape->mMaxZ + poi->mPos.z;
            mTargetPos = BlockPos((x0 + x1) * 0.5, (y0 + y1) * 0.5, (z0 + z1) * 0.5);
            double radius = static_cast<double>(poi->mRadius);
            mPOIBox = AABB(x0 - radius, y0 - radius, z0 - radius, x1 + radius, y1 + radius, z1 + radius);
        }
    }
    return checkReach(mTargetPos, mUseAABB);
}

boost::shared_ptr<POIInstance> MoveToPOIGoal::getPOI(int poiType)
{
    DwellerComponent* dweller = mMob->getDweller();
    if (dweller == NULL)
        return boost::shared_ptr<POIInstance>();
    boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
    if (village == NULL)
        return boost::shared_ptr<POIInstance>();
    return village->getClaimedPOI(mMob->getUUID(), poiType);
}

bool MoveToPOIGoal::checkReach(const BlockPos& pos, bool useAABB)
{
    if (useAABB)
    {
        if (touchesPOIBox(*mMob->getBoundingBox()))
        {
            mReachedTarget = true;
            return true;
        }
    }
    else if (mMob->distanceToSqr(pos) <= mGoalRadiusSq)
    {
        mReachedTarget = true;
        return true;
    }

    BlockPos sides[4] = {pos.north(), pos.south(), pos.west(), pos.east()};
    PathNavigation* navigation = mMob->getNavigation();
    for (int i = 0; i < 4; ++i)
    {
        Path* path = navigation->createPath(sides[i]);
        if (path == NULL)
            continue;
        Node* end = path->getSize() > 0 ? path->last() : NULL;
        if (end == NULL)
        {
            delete path;
            continue;
        }
        bool complete = end->x == sides[i].x && end->y == sides[i].y && end->z == sides[i].z;
        if (mRejectPartialPaths && !complete && end->y != sides[i].y)
        {
            delete path;
            continue;
        }

        delete mPath;
        mPath = path;
        double endX = static_cast<double>(end->x) + 0.5;
        double endY = static_cast<double>(end->y) + 0.5;
        double endZ = static_cast<double>(end->z) + 0.5;
        if (useAABB)
        {
            const AABB* box = mMob->getBoundingBox();
            double halfX = (box->mMaxX - box->mMinX) * 0.5;
            double halfY = (box->mMaxY - box->mMinY) * 0.5;
            double halfZ = (box->mMaxZ - box->mMinZ) * 0.5;
            AABB atEnd(endX - halfX, endY - halfY, endZ - halfZ, endX + halfX, endY + halfY, endZ + halfZ);
            return complete || touchesPOIBox(atEnd);
        }
        if (complete)
            return true;
        double xd = endX - static_cast<double>(pos.x);
        double yd = endY - static_cast<double>(pos.y);
        double zd = endZ - static_cast<double>(pos.z);
        return xd * xd + yd * yd + zd * zd <= mGoalRadiusSq;
    }
    return false;
}

void MoveToPOIGoal::updateSkipCount()
{
    boost::shared_ptr<POIInstance> poi = getPOI(mPOIType);
    if (poi == NULL)
        return;
    if (mPathFailed || mTryTicks > mMaxTryTicks)
    {
        ++poi->mSkipCount;
        ServerLevel* level = dynamic_cast<ServerLevel*>(mMob->mLevel);
        if (level != NULL)
            poi->spawnParticles(level, PARTICLE_ANGRY_VILLAGER);
    }
    else
    {
        poi->mSkipCount = 0;
    }
}

bool MoveToPOIGoal::touchesPOIBox(const AABB& box)
{
    return box.mMaxX > mPOIBox.mMinX && mPOIBox.mMaxX > box.mMinX && box.mMaxY > mPOIBox.mMinY
           && mPOIBox.mMaxY > box.mMinY && box.mMaxZ > mPOIBox.mMinZ && mPOIBox.mMaxZ > box.mMinZ;
}
