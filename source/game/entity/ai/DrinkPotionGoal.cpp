#include "game/entity/ai/DrinkPotionGoal.hpp"

#include <boost/shared_ptr.hpp>

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/AttributeModifier.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/EquipmentSlot.hpp"
#include "game/core/WanderingTrader.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/MobEffectInstance.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/PotionUtils.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/Player.hpp"

DrinkPotionGoal::DrinkPotionGoal(Mob* mob, float speedModifier, const std::vector<PotionEntry>& potions)
    : Goal(),
      mMob(mob),
      mSpeedModifier(speedModifier),
      mPotions(potions),
      mCheckCounter(0),
      mUseTime(0)
{
    mSpeedPenalty = (new AttributeModifier(eMODIFIER_ID_PotionMoveSlowdown, speedModifier, 0))->setSerialize(false);
}

DrinkPotionGoal::~DrinkPotionGoal()
{
    delete mSpeedPenalty;
}

bool DrinkPotionGoal::canUse()
{
    if (mCheckCounter++ <= 4)
        return false;
    mCheckCounter = 0;

    Random* random = mMob->getRandom();
    for (std::vector<PotionEntry>::iterator it = mPotions.begin(); it != mPotions.end(); ++it)
    {
        if (!(random->nextFloat() < it->mChance) || it->mCondition == NULL || !it->mCondition(mMob))
            continue;
        if (it->mPotion == NULL)
            return false;

        mMob->setItemSlot(EquipmentSlot::MAINHAND,
                          PotionUtils::setPotion(not_null_ptr<ItemInstance>(new ItemInstance(Items::potion)),
                                                 it->mPotion));
        not_null_ptr<ItemInstance> item = mMob->getMainHandItem();
        if (item->isEmpty())
            return false;
        mUseTime = item->getUseDuration();
        mMob->setUsingItemFlag(true);
        AttributeInstance* speed = mMob->getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED);
        speed->removeModifier(mSpeedPenalty);
        speed->addModifier(new AttributeModifier(*mSpeedPenalty));
        return true;
    }
    return false;
}

bool DrinkPotionGoal::canContinueToUse()
{
    return mMob->isUsingItemFlag();
}

void DrinkPotionGoal::stop()
{
    mMob->setItemSlot(EquipmentSlot::MAINHAND, ItemInstance::EMPTY);
    mMob->getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->removeModifier(mSpeedPenalty);
    mUseTime = 0;
}

void DrinkPotionGoal::tick()
{
    if (mUseTime-- >= 1)
        return;

    mMob->setUsingItemFlag(false);
    not_null_ptr<ItemInstance> item = mMob->getMainHandItem();
    if (item->getItem() != Items::potion)
        return;

    std::vector<MobEffectInstance*>* effects = PotionUtils::getMobEffects(item);
    if (effects != NULL)
    {
        for (std::vector<MobEffectInstance*>::iterator it = effects->begin(); it != effects->end(); ++it)
            mMob->addEffect(new MobEffectInstance(*it), boost::shared_ptr<Entity>());
        delete effects;
    }

    const SoundEvent* sound = SoundEvents::GENERIC_DRINK;
    if (mMob->GetType() == EntityType::WANDERING_TRADER)
        sound = static_cast<WanderingTrader*>(mMob)->getDrinkingSound(item);
    mMob->mLevel->playSound(boost::shared_ptr<Player>(), mMob->mX, mMob->mY, mMob->mZ, sound, mMob->getSoundSource(),
                            1.0f, 0.8f + mMob->getRandom()->nextFloat() * 0.4f, 16.0f);
}
