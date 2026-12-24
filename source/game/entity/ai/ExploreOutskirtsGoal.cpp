#include "game/entity/ai/ExploreOutskirtsGoal.hpp"

#include <cmath>

#include "game/entity/ai/PathNavigation.hpp"
#include "game/util/RandomPos.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/PathfinderMob.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/VillageManager.hpp"

ExploreOutskirtsGoal::ExploreOutskirtsGoal(Mob* mob, int maxWaitTicks, float speedModifier, float exploreDistance)
    : mMob(mob),
      mSpeedModifier(speedModifier),
      mExploreDistance(exploreDistance),
      mMaxWaitTicks(static_cast<unsigned long long>(maxWaitTicks)),
      mMaxTravelTicks(1200),
      mTimer(0),
      mWaitTicks(0),
      mTravelTicks(0),
      mTravelling(false),
      mFailed(false),
      mTargetX(0.0),
      mTargetY(0.0),
      mTargetZ(0.0)
{
    setRequiredControlFlags(3);
}

bool ExploreOutskirtsGoal::canUse()
{
    if (mMob->getNavigation() == NULL)
        return false;
    DwellerComponent* dweller = mMob->getDweller();
    if (dweller == NULL)
        return false;
    boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
    if (village == NULL)
        return false;

    const AABB& bounds = village->mBounds;
    double x = mMob->mXo;
    double y = mMob->mYo;
    double z = mMob->mZo;
    bool inside = bounds.mMinX + 5.0 < x && x < bounds.mMaxX - 5.0 && bounds.mMinY < y && y < bounds.mMaxY
                  && bounds.mMinZ + 5.0 < z && z < bounds.mMaxZ - 5.0;
    if (inside)
        return false;

    double xSize = bounds.mMaxX - bounds.mMinX;
    double zSize = bounds.mMaxZ - bounds.mMinZ;
    int perimeter = static_cast<int>(std::floor((xSize + zSize) * 2.0));
    if (perimeter <= 0)
        return false;
    int step = mMob->getRandom()->nextInt(perimeter);
    double edgeX = bounds.mMinX;
    double edgeZ = bounds.mMinZ;
    if (xSize > static_cast<double>(step))
    {
        edgeX = bounds.mMinX + step;
    }
    else
    {
        step -= static_cast<int>(std::floor(xSize));
        if (zSize > static_cast<double>(step))
        {
            edgeX = bounds.mMaxX;
            edgeZ = bounds.mMinZ + step;
        }
        else
        {
            step -= static_cast<int>(std::floor(zSize));
            if (xSize > static_cast<double>(step))
            {
                edgeX = bounds.mMaxX - step;
                edgeZ = bounds.mMaxZ;
            }
            else
            {
                step -= static_cast<int>(std::floor(xSize));
                if (zSize > static_cast<double>(step))
                    edgeZ = bounds.mMaxZ - step;
            }
        }
    }

    double xd = edgeX - (bounds.mMinX + bounds.mMaxX) * 0.5;
    double yd = y - (bounds.mMinY + bounds.mMaxY) * 0.5;
    double zd = edgeZ - (bounds.mMinZ + bounds.mMaxZ) * 0.5;
    double length = std::sqrt(xd * xd + yd * yd + zd * zd);
    if (length < 1.0E-4)
    {
        xd = 0.0;
        yd = 0.0;
        zd = 0.0;
    }
    else
    {
        xd /= length;
        yd /= length;
        zd /= length;
    }
    double distance = static_cast<double>(mExploreDistance);
    mTargetX = edgeX + xd * distance;
    mTargetY = y + yd * distance;
    mTargetZ = edgeZ + zd * distance;
    mTargetY = static_cast<double>(mMob->mLevel->getHeightmapPos(BlockPos(mTargetX, mTargetY, mTargetZ)).y);
    return true;
}

bool ExploreOutskirtsGoal::canContinueToUse()
{
    if (mFailed)
        return false;
    if (mTravelling)
        return mTravelTicks < mMaxTravelTicks;
    return mTimer < mMaxWaitTicks;
}

void ExploreOutskirtsGoal::start()
{
    mMob->getNavigation()->moveTo(mTargetX, mTargetY, mTargetZ, static_cast<double>(mSpeedModifier));
    mTravelling = true;
}

void ExploreOutskirtsGoal::stop()
{
    PathNavigation* navigation = mMob->getNavigation();
    if (navigation != NULL)
        navigation->stop();
    mTimer = 0;
    mWaitTicks = 0;
    mTravelTicks = 0;
    mTravelling = false;
    mFailed = false;
}

void ExploreOutskirtsGoal::tick()
{
    PathNavigation* navigation = mMob->getNavigation();
    Random* random = mMob->getRandom();
    if (mTravelling)
    {
        if (navigation->isDone())
        {
            BlockPos target(mTargetX, mTargetY, mTargetZ);
            if (mMob->distanceToSqr(target) < 2.25)
            {
                mTravelling = false;
                mWaitTicks = static_cast<unsigned long long>(60 + random->nextInt(static_cast<int>(mMaxWaitTicks) - 60));
            }
            else if (mTravelTicks < mMaxTravelTicks
                     && !navigation->moveTo(mTargetX, mTargetY, mTargetZ, static_cast<double>(mSpeedModifier)))
            {
                mFailed = true;
                return;
            }
        }
        ++mTravelTicks;
        return;
    }

    if (++mTimer <= mWaitTicks || !navigation->isDone())
        return;
    boost::shared_ptr<PathfinderMob> pathfinder = boost::dynamic_pointer_cast<PathfinderMob>(mMob->shared_from_this());
    if (pathfinder != NULL)
    {
        Vec3* pos = RandomPos::getPos(pathfinder, 5, 3, -1);
        if (pos != NULL)
        {
            mTargetX = pos->x;
            mTargetY = pos->y;
            mTargetZ = pos->z;
            navigation->moveTo(mTargetX, mTargetY, mTargetZ, static_cast<double>(mSpeedModifier));
        }
    }
    mWaitTicks = static_cast<unsigned long long>(30 + random->nextInt(static_cast<int>(mMaxWaitTicks / 2) - 30));
}
