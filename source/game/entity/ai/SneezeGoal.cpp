#include "game/entity/ai/SneezeGoal.hpp"

#include <typeinfo>
#include <vector>
#include <boost/shared_ptr.hpp>

#include "game/core/BuiltInLootTables.hpp"
#include "game/core/JumpControl.hpp"
#include "game/core/Mth.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/core/LootTable.hpp"
#include "game/core/LootTableContext.hpp"
#include "game/core/LootTables.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/world/generation/Player.hpp"

static const unsigned char SNEEZE_EVENT = 41;

SneezeGoal::SneezeGoal(Mob* mob, float cooldownSeconds, float probability, float dropItemChance,
                       float prepareSeconds, float withinRadius, ResourceLocation* lootTable,
                       const SoundEvent* sound, const SoundEvent* prepareSound, unsigned long long reactingType)
    : mProbability(probability),
      mPrepareCounter(0),
      mDropItemChance(dropItemChance),
      mLootTable(lootTable),
      mSound(sound),
      mPrepareSound(prepareSound),
      mPrepareSeconds(prepareSeconds),
      mReactingType(reactingType),
      mWithinRadius(withinRadius),
      mMob(mob),
      mRandom(mob->mLevel->mRandom)
{
    mCooldown = Mth::floor(cooldownSeconds * 20.0f);
    mCooldownCounter = mCooldown;
    setRequiredControlFlags(3);
}

bool SneezeGoal::canUse()
{
    if (mCooldownCounter >= 1)
    {
        mCooldownCounter--;
        return false;
    }
    return mRandom->nextFloat() <= mProbability;
}

bool SneezeGoal::canContinueToUse()
{
    return mPrepareCounter > 0;
}

void SneezeGoal::start()
{
    mMob->setSharedFlag(Entity::FLAG_SNEEZING, true);
    if (mPrepareSound != NULL)
    {
        float pitch = (mRandom->nextFloat() - mRandom->nextFloat()) * 0.2f + 1.0f;
        mMob->mLevel->playSound(boost::shared_ptr<Player>(), mMob->mX, mMob->mY, mMob->mZ, mPrepareSound,
                                mMob->getSoundSource(), 1.0f, pitch, 16.0f);
    }
    mPrepareCounter = Mth::floor(mPrepareSeconds * 20.0f);
}

void SneezeGoal::stop()
{
    mMob->setSharedFlag(Entity::FLAG_SNEEZING, false);
    mCooldownCounter = mCooldown;
}

void SneezeGoal::tick()
{
    if (mPrepareCounter >= 1)
    {
        mPrepareCounter--;
        if (mPrepareCounter + 1 != 1)
            return;
    }

    if (mSound != NULL)
    {
        float pitch = (mRandom->nextFloat() - mRandom->nextFloat()) * 0.2f + 1.0f;
        mMob->mLevel->playSound(boost::shared_ptr<Player>(), mMob->mX, mMob->mY, mMob->mZ, mSound,
                                mMob->getSoundSource(), 1.0f, pitch, 16.0f);
    }

    boost::shared_ptr<Entity> self = mMob->shared_from_this();
    mMob->mLevel->broadcastEntityEvent(self, SNEEZE_EVENT, 0);

    AABB* box = mMob->mBoundingBox->grow(mWithinRadius, mWithinRadius, mWithinRadius);
    std::vector<boost::shared_ptr<Entity> >* nearby = mMob->mLevel->getEntitiesOfClass(typeid(Mob), box);
    for (std::vector<boost::shared_ptr<Entity> >::iterator it = nearby->begin(); it != nearby->end(); ++it)
    {
        boost::shared_ptr<Mob> other = boost::dynamic_pointer_cast<Mob>(*it);
        if (other == NULL || !reacts(other.get()))
            continue;
        if (mMob->getVehicle() == other || other->getVehicle() == self)
            continue;
        if (other->getJumpControl() != NULL)
            other->getJumpControl()->jump();
    }
    delete nearby;

    if (mDropItemChance > 0.0f && Mth::nextFloat(mRandom, 0.0f, 1.0f) <= mDropItemChance && mLootTable != NULL)
    {
        LootTable* lootTable = mMob->mLevel->getLootTables()->get(mLootTable);
        LootTableContext::Builder* builder =
            (new LootTableContext::Builder(static_cast<ServerLevel*>(mMob->mLevel)))->withLootedEntity(self);
        LootTableContext context = builder->build();
        std::vector<not_null_ptr<ItemInstance> >* items = lootTable->getRandomItems(mRandom, context);
        for (std::vector<not_null_ptr<ItemInstance> >::iterator it = items->begin(); it != items->end(); ++it)
        {
            mMob->spawnAtLocation(*it, 0.0f);
        }
        delete items;
        delete builder;
    }
}

bool SneezeGoal::reacts(Mob* other)
{
    if (other->isBaby())
        return false;
    if (other->GetType() != mReactingType)
        return false;
    if (other->isInWater())
        return false;
    return other->mOnGround;
}

std::wstring SneezeGoal::getName()
{
    return L"SneezeGoal";
}
