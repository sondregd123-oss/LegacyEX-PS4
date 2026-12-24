#include "game/entity/ai/SnackGoal.hpp"

#include <typeinfo>
#include <vector>
#include <boost/shared_ptr.hpp>

#include "game/core/EquipmentSlot.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Panda.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/core/Path.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockPos.hpp"

SnackGoal::SnackGoal(Panda* panda, Item** items, unsigned int itemCount, float cooldownSeconds,
                     float minCooldownSeconds, float stopChance)
    : mPanda(panda), mItems(items), mItemCount(itemCount), mNextSnackTick(0), mPath(NULL)
{
    int cooldown = Mth::floor(cooldownSeconds * 20.0f);
    mCooldown = cooldown > 0 ? cooldown : 1;
    int minCooldown = Mth::floor(minCooldownSeconds * 20.0f);
    mMinCooldown = minCooldown > 0 ? minCooldown : 0;
    mStopChance = stopChance < 0.0f ? 0.0f : (stopChance > 1.0f ? 1.0f : stopChance);
    mRandom = panda->mLevel->mRandom;
    setRequiredControlFlags(7);
}

SnackGoal::~SnackGoal()
{
    delete mPath;
}

bool SnackGoal::isSnack(Item* item)
{
    for (unsigned int i = 0; i < mItemCount; ++i)
    {
        if (mItems[i] == item)
            return true;
    }
    return false;
}

bool SnackGoal::canUse()
{
    if (mPanda->mTickCount < mNextSnackTick || mPanda->isBaby() || mPanda->getSharedFlag(Entity::FLAG_SITTING)
        || mPanda->isInWater() || mPanda->getNavigation() == NULL)
        return false;

    if (isSnack(mPanda->getItemSlot(EquipmentSlot::MAINHAND)->getItem()))
        return true;

    bool found = false;
    AABB* box = mPanda->mBoundingBox->grow(6.0, 6.0, 6.0);
    std::vector<boost::shared_ptr<Entity> >* items = mPanda->mLevel->getEntitiesOfClass(typeid(ItemEntity), box);
    for (std::vector<boost::shared_ptr<Entity> >::iterator it = items->begin(); it != items->end(); ++it)
    {
        boost::shared_ptr<ItemEntity> itemEntity = boost::dynamic_pointer_cast<ItemEntity>(*it);
        if (itemEntity == NULL || !isSnack(itemEntity->getItem()->getItem()))
            continue;

        mTarget = itemEntity;
        delete mPath;
        mPath = mPanda->getNavigation()->createPath(itemEntity);
        if (mPath != NULL)
        {
            found = true;
            break;
        }
    }
    delete items;
    return found;
}

bool SnackGoal::canContinueToUse()
{
    if (mPanda->getMainHandItem()->isEmpty())
    {
        boost::shared_ptr<Entity> target = mTarget.lock();
        if (target == NULL || !target->isAlive() || mPanda->getNavigation()->getPath() == NULL)
            return false;
        if (!mPanda->isWithinRestriction(BlockPos(target->mX, target->mY, target->mZ)))
            return false;
    }

    if (mPanda->isInWater())
        return false;
    return mRandom->nextFloat() >= mStopChance;
}

void SnackGoal::start()
{
    AABB* box = mPanda->mBoundingBox->grow(6.0, 6.0, 6.0);
    std::vector<boost::shared_ptr<Entity> >* items = mPanda->mLevel->getEntitiesOfClass(typeid(ItemEntity), box);

    if (!items->empty() && mPanda->getItemSlot(EquipmentSlot::MAINHAND)->isEmpty())
    {
        mPanda->getNavigation()->moveTo(mPath, 1.2000000476837158);
        mPath = NULL;
    }
    else if (!mPanda->getMainHandItem()->isEmpty())
    {
        mPanda->getNavigation()->stop();
        mPanda->setSharedFlag(Entity::FLAG_SITTING, false);
        mPanda->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
        mPanda->setTarget(boost::shared_ptr<LivingEntity>());
    }
    mNextSnackTick = 0;
    delete items;
}

void SnackGoal::stop()
{
    not_null_ptr<ItemInstance> held = mPanda->getMainHandItem();
    if (!held->isEmpty())
    {
        boost::shared_ptr<ItemEntity> dropped(new ItemEntity(mPanda->mLevel, mPanda->mX, mPanda->mY, mPanda->mZ, held));
        mPanda->mLevel->addEntity(dropped);
        mNextSnackTick = mRandom->nextInt(mCooldown) + mMinCooldown + mPanda->mTickCount;
    }

    mPanda->setItemSlot(EquipmentSlot::MAINHAND, ItemInstance::EMPTY);
    mPanda->setSharedFlag(Entity::FLAG_SITTING, true);
    mPanda->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
    mPanda->setSharedFlag(Entity::FLAG_EATING, false);
    mPanda->setEatCounter(0);
    mTarget.reset();
    mPanda->getNavigation()->stop();
    delete mPath;
    mPath = NULL;
}

void SnackGoal::tick()
{
    not_null_ptr<ItemInstance> held = mPanda->getMainHandItem();

    if (held->isEmpty())
    {
        if (mPanda->getNavigation()->isDone())
            return;

        boost::shared_ptr<Entity> target = mTarget.lock();
        if (target == NULL || !target->isAlive())
            return;

        mPanda->getLookControl()->setLookAt(target, 30.0f, 30.0f);
        if (mPanda->distanceToSqr(target) > 4.0)
            return;

        boost::shared_ptr<ItemEntity> itemEntity = boost::dynamic_pointer_cast<ItemEntity>(target);
        not_null_ptr<ItemInstance> snack = itemEntity->getItem();
        mPanda->setItemSlot(EquipmentSlot::MAINHAND,
                            not_null_ptr<ItemInstance>(new ItemInstance(snack->getItem(), 1)));
        if (snack->getCount() == 1)
            itemEntity->remove();
        else
            snack->shrink(1);

        mTarget.reset();
        mPanda->setSharedFlag(Entity::FLAG_SITTING, false);
        mPanda->getNavigation()->stop();
        mPanda->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
        return;
    }

    if (mPanda->getSharedFlag(Entity::FLAG_SITTING) && !mPanda->getSharedFlag(Entity::FLAG_EATING)
        && isSnack(held->getItem()) && mRandom->nextInt(80) == 0)
    {
        mPanda->setSharedFlag(Entity::FLAG_EATING, true);
        return;
    }

    if (!mPanda->getSharedFlag(Entity::FLAG_EATING))
    {
        if (!mPanda->getSharedFlag(Entity::FLAG_SITTING) && !mPanda->getSharedFlag(Entity::FLAG_TRANSITION_SITTING))
            mPanda->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
        return;
    }

    int eatCounter = mPanda->getEatCounter();
    if (eatCounter % 5 == 0)
    {
        mPanda->mLevel->broadcastEntityEvent(mPanda->shared_from_this(), EntityEvent::EAT_ITEM_PARTICLES,
                                             Item::getId(held->getItem()));
    }
    if (eatCounter > 100 && isSnack(held->getItem()) && mRandom->nextInt(20) == 0)
    {
        mPanda->setItemSlot(EquipmentSlot::MAINHAND, ItemInstance::EMPTY);
        mPanda->setSharedFlag(Entity::FLAG_EATING, false);
    }
    mPanda->setEatCounter(eatCounter + 1);
}

std::wstring SnackGoal::getName()
{
    return L"SnackGoal";
}
