#include "game/entity/ai/PickupItemsGoal.hpp"

#include <typeinfo>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/core/EntityType.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/Path.hpp"
#include "game/core/Sensing.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/PathfinderMob.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/SimpleContainer.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/Villager.hpp"

PickupItemsGoal::PickupItemsGoal(Mob* mob, bool trackTarget, int searchRange, float speedModifier, double goalRadius)
    : Goal(),
      mMob(mob),
      mSearchRange(searchRange),
      mSpeedModifier(speedModifier),
      mTrackTarget(trackTarget),
      mPath(NULL),
      mGoalRadiusSq(goalRadius * goalRadius),
      mRepathTimer(0)
{
    setRequiredControlFlags(3);
}

PickupItemsGoal::~PickupItemsGoal()
{
    delete mPath;
}

static bool canAddItem(SimpleContainer* container, const not_null_ptr<ItemInstance>& item)
{
    if (item->isEmpty())
        return false;
    for (unsigned int slot = 0; slot < container->getContainerSize(); ++slot)
    {
        not_null_ptr<ItemInstance> current = container->getItem(slot);
        if (current->isEmpty())
            return true;
        if (current->sameItem(item) && current->getCount() < current->getMaxStackSize())
            return true;
    }
    return false;
}

bool PickupItemsGoal::canUse()
{
    if (!mMob->hasShareables() || mMob->getNavigation() == NULL)
        return false;
    if (!mMob->mLevel->getGameRules()->getBoolean(GameRules::RULE_MOBGRIEFING))
        return false;

    double range = static_cast<double>(mSearchRange);
    std::vector<boost::shared_ptr<Entity> >* entities =
        mMob->mLevel->getEntitiesOfClass(typeid(ItemEntity), mMob->getBoundingBox()->grow(range, 3.0, range));
    Villager* villager = dynamic_cast<Villager*>(mMob);
    SimpleContainer* inventory = villager != NULL ? villager->getInventory() : NULL;
    BlockPos mobPos(mMob);
    boost::shared_ptr<ItemEntity> found;
    if (entities != NULL)
    {
        for (std::vector<boost::shared_ptr<Entity> >::iterator it = entities->begin(); it != entities->end(); ++it)
        {
            if ((*it)->mRemoved || (*it)->GetType() != EntityType::ITEM_ENTITY)
                continue;
            boost::shared_ptr<ItemEntity> itemEntity = boost::static_pointer_cast<ItemEntity>(*it);
            if (itemEntity->hasPickUpDelay() || !mMob->wantsShareable(itemEntity->getItem()))
                continue;
            if (inventory != NULL && !canAddItem(inventory, itemEntity->getItem()))
                continue;
            if (found != NULL && mobPos.distSqr(itemEntity->mX, itemEntity->mY, itemEntity->mZ) >= 0.0)
                continue;
            found = itemEntity;
        }
        delete entities;
    }
    if (found == NULL)
        return false;

    mTarget = found;
    delete mPath;
    mPath = mMob->getNavigation()->createPath(found);
    return mPath != NULL;
}

bool PickupItemsGoal::canContinueToUse()
{
    if (!mMob->hasShareables())
        return false;
    boost::shared_ptr<ItemEntity> target = mTarget.lock();
    if (target == NULL || !target->isAlive())
        return false;
    PathfinderMob* pathfinder = dynamic_cast<PathfinderMob*>(mMob);
    return pathfinder == NULL || pathfinder->isWithinRestriction(BlockPos(target));
}

void PickupItemsGoal::start()
{
    mMob->getNavigation()->moveTo(mPath, static_cast<double>(mSpeedModifier));
    mPath = NULL;
    mRepathTimer = 10;
}

void PickupItemsGoal::stop()
{
    mTarget.reset();
    mMob->getNavigation()->stop();
    mMob->getLookControl()->setLookRotation(Vec3::newTemp(0.0, mMob->getLookAngle()->y, 0.0), 30.0f, 150.0f);
}

void PickupItemsGoal::tick()
{
    boost::shared_ptr<ItemEntity> target = mTarget.lock();
    if (target == NULL || !target->isAlive())
        return;

    mMob->getLookControl()->setLookAt(target, 30.0f, 30.0f);
    double distance = mMob->distanceToSqr(target);
    --mRepathTimer;
    bool repath = mRepathTimer <= 0;
    if (!mTrackTarget && !mMob->getSensing()->canSee(target))
        repath = false;
    if (repath && target->distanceToSqr(target) >= mGoalRadiusSq)
    {
        mRepathTimer = 4 + mMob->getRandom()->nextInt(7);
        if (distance > 1024.0)
            mRepathTimer += 10;
        else if (distance > 256.0)
            mRepathTimer += 5;
        if (!mMob->getNavigation()->moveTo(target, static_cast<double>(mSpeedModifier)))
            mRepathTimer += 15;
    }
    if (distance > mGoalRadiusSq)
        return;

    mMob->pickUpItem(target);
    mTarget.reset();
}
