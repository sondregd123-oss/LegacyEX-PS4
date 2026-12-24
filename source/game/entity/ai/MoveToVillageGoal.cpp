#include "game/entity/ai/MoveToVillageGoal.hpp"

#include <boost/shared_ptr.hpp>

#include "game/core/Mth.hpp"
#include "game/core/Node.hpp"
#include "game/core/Path.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/VillageManager.hpp"

static bool isInside(const AABB& box, double x, double y, double z)
{
    return x > box.mMinX && x < box.mMaxX && y > box.mMinY && y < box.mMaxY && z > box.mMinZ && z < box.mMaxZ;
}

MoveToVillageGoal::MoveToVillageGoal(Mob* mob, float speedModifier, float goalRadius, int cooldownTime, int unknown,
                                     int searchRange)
    : BaseMoveToGoal(mob, speedModifier, 3.0f, goalRadius, 1200, 1200),
      mCooldownTime(cooldownTime),
      mUnknown(unknown),
      mSearchRange(searchRange),
      mReachedVillage(false)
{
    setRequiredControlFlags(1);
    setStartTickBase(50);
}

boost::shared_ptr<VillageDwelling> MoveToVillageGoal::getVillage()
{
    DwellerComponent* dweller = mMob->getDweller();
    if (dweller == NULL)
        return boost::shared_ptr<VillageDwelling>();
    return dweller->getVillage();
}

bool MoveToVillageGoal::canUse()
{
    if (!BaseMoveToGoal::canUse())
        return false;
    boost::shared_ptr<VillageDwelling> village = getVillage();
    if (village == NULL)
        return false;
    return !isInside(village->mBounds, mMob->mX, mMob->mY, mMob->mZ);
}

bool MoveToVillageGoal::canContinueToUse()
{
    if (!BaseMoveToGoal::canContinueToUse())
        return false;
    boost::shared_ptr<VillageDwelling> village = getVillage();
    if (village == NULL)
        return false;
    bool outside = !isInside(village->mBounds, mMob->mX, mMob->mY, mMob->mZ);
    float distance = static_cast<float>(mMob->distanceToSqr(getMoveToTarget()));
    if (static_cast<double>(distance) < mGoalRadiusSq + mGoalRadiusSq)
        return outside && mReachedVillage;
    return true;
}

void MoveToVillageGoal::start()
{
    BlockPos target(0, 0, 0);
    boost::shared_ptr<VillageDwelling> village = getVillage();
    if (village != NULL)
    {
        const AABB& bounds = village->mBounds;
        Random* random = mMob->getRandom();
        int x = Mth::nextInt(random, static_cast<int>(bounds.mMinX), static_cast<int>(bounds.mMaxX));
        int z = Mth::nextInt(random, static_cast<int>(bounds.mMinZ), static_cast<int>(bounds.mMaxZ));
        int y = Mth::nextInt(random, static_cast<int>(bounds.mMinY), static_cast<int>(bounds.mMaxY));
        target = BlockPos(x, y, z);
        target = BlockPos(x, mMob->mLevel->getHeightmapPos(target).y, z);
    }
    mTargetPos = target;
}

void MoveToVillageGoal::tick()
{
    BaseMoveToGoal::tick();
    if (mMob->getNavigation() != NULL && isNearPathEnd(static_cast<float>(mGoalRadiusSq)))
        moveMobToBlock();
    if (mReachedVillage)
        return;
    boost::shared_ptr<VillageDwelling> village = getVillage();
    if (village != NULL && isInside(village->mBounds, mMob->mX, mMob->mY, mMob->mZ))
        mReachedVillage = true;
}

bool MoveToVillageGoal::isNearPathEnd(float radius)
{
    Path* path = mMob->getNavigation()->getPath();
    if (path == NULL)
        return false;
    if (path->getIndex() >= path->getSize())
        return true;
    Node* end = path->last();
    float distance = static_cast<float>(mMob->distanceToSqr(BlockPos(end->x, end->y, end->z)));
    return radius * radius > distance;
}

bool MoveToVillageGoal::isValidTarget(Level* level, const BlockPos& pos)
{
    boost::shared_ptr<VillageDwelling> village = getVillage();
    if (village == NULL)
        return false;
    return isInside(village->mBounds, pos.x, pos.y, pos.z);
}

void MoveToVillageGoal::moveMobToBlock()
{
    float followRange =
        static_cast<float>(mMob->getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->getValue());
    double dx = static_cast<double>(mTargetPos.x) - mMob->mX;
    double dy = static_cast<double>(mTargetPos.y) - mMob->mY;
    double dz = static_cast<double>(mTargetPos.z) - mMob->mZ;
    Vec3* direction = Vec3::newTemp(dx, dy, dz)->normalize();
    double step = static_cast<double>(followRange * 0.75f);
    double x = mMob->mX + direction->x * step;
    double y = mMob->mY + direction->y * step;
    double z = mMob->mZ + direction->z * step;
    y = static_cast<double>(mMob->mLevel->getHeightmapPos(BlockPos(Mth::floor(x), Mth::floor(y), Mth::floor(z))).y);
    mMob->getNavigation()->moveTo(x, y, z, mSpeedModifier);
}
