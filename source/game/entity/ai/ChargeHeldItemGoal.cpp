#include "game/entity/ai/ChargeHeldItemGoal.hpp"

#include "game/core/InteractionHand.hpp"
#include "game/core/Mth.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/item/CrossbowItem.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"

ChargeHeldItemGoal::ChargeHeldItemGoal(Mob* mob, const std::vector<not_null_ptr<ItemInstance> >& items)
    : mMob(mob), mTicks(0), mItems(items)
{
}

bool ChargeHeldItemGoal::isHoldingCrossbow()
{
    not_null_ptr<ItemInstance> held = mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand);
    return !held->isEmpty() && held->getItem() == Items::crossbow;
}

bool ChargeHeldItemGoal::canUse()
{
    if (!isHoldingCrossbow())
        return false;
    if (CrossbowItem::isCharged(mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand)))
        return false;
    return !mItems.empty();
}

bool ChargeHeldItemGoal::canContinueToUse()
{
    if (!isHoldingCrossbow())
        return false;
    return !CrossbowItem::isCharged(mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand));
}

void ChargeHeldItemGoal::start()
{
    mTicks = mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand)->getUseDuration();
    mMob->startUsingItem(InteractionHand::eInteractionHand_MainHand);
    mMob->setChargeAmount(0);
    CrossbowItem::setChargeAmount(mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand), 0);
}

void ChargeHeldItemGoal::stop()
{
    mTicks = 0;
    mMob->stopUsingItem();
    mMob->setChargeAmount(0);
    not_null_ptr<ItemInstance> held = mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand);
    if (!held->isEmpty())
        CrossbowItem::setChargeAmount(held, 0);
}

void ChargeHeldItemGoal::tick()
{
    int duration = mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand)->getUseDuration();
    --mTicks;
    int amount = (duration - mTicks) * 127 / duration;
    mMob->setChargeAmount(amount);
    CrossbowItem::setChargeAmount(mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand), amount);

    if (mTicks < 1)
    {
        int index = Mth::nextInt(mMob->getRandom(), 0, static_cast<int>(mItems.size()) - 1);
        CrossbowItem::setChargedItem(mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand), mItems[index]);
        CrossbowItem::setCharged(mMob->getItemInHand(InteractionHand::eInteractionHand_MainHand), true);
    }
}

std::wstring ChargeHeldItemGoal::getName()
{
    return L"ChargeHeldItem";
}
