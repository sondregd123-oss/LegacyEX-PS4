#include "game/entity/ai/TradeInterestGoal.hpp"

#include <algorithm>
#include <typeinfo>
#include <vector>

#include "game/core/InteractionHand.hpp"
#include "game/core/Merchant.hpp"
#include "game/core/Sensing.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/MerchantRecipe.hpp"
#include "game/item/MerchantRecipeList.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/Player.hpp"

static bool sameItem(const not_null_ptr<ItemInstance>& a, const not_null_ptr<ItemInstance>& b)
{
    if (b->isEmpty() || b->getCount() <= 0)
        return false;
    return a->getItem() == b->getItem() && a->getAuxValue() == b->getAuxValue();
}

class TradeInterestDistanceSorter
{
public:
    explicit TradeInterestDistanceSorter(Mob* mob) : mMob(mob) {}

    bool operator()(const boost::shared_ptr<Entity>& a, const boost::shared_ptr<Entity>& b) const
    {
        return mMob->distanceToSqr(a) < mMob->distanceToSqr(b);
    }

private:
    Mob* mMob;
};

TradeInterestGoal::TradeInterestGoal(Mob* mob, float withinRadius, float interestTime, float removeItemTime,
                                     float carriedItemSwitchTime, float cooldown)
    : Goal(),
      mMob(mob),
      mMerchant(dynamic_cast<Merchant*>(mob)),
      mActive(false),
      mStillShowing(false),
      mWithinRadius(withinRadius),
      mOfferCursor(0),
      mCarriedItem(ItemInstance::EMPTY),
      mPlayerItem(ItemInstance::EMPTY),
      mSwitchTimer(0),
      mRemoveTimer(0),
      mInterestTimer(0),
      mCooldownTimer(0)
{
    mInterestTicks = static_cast<unsigned long long>(interestTime * 20.0f);
    mInterestTicksWhenLooking = static_cast<unsigned long long>(static_cast<float>(mInterestTicks) * 0.5f);
    mRemoveItemTicks = static_cast<unsigned long long>(removeItemTime * 20.0f);
    mSwitchTicks = static_cast<unsigned long long>(carriedItemSwitchTime * 20.0f);
    mCooldownTicks = static_cast<unsigned long long>(cooldown * 20.0f);
    setRequiredControlFlags(3);
    mCooldownTimer = mCooldownTicks;
}

TradeInterestGoal::~TradeInterestGoal()
{
}

void TradeInterestGoal::setCarriedItem(const not_null_ptr<ItemInstance>& item)
{
    mCarriedItem = item;
    mMob->setItemInHand(InteractionHand::eInteractionHand_MainHand, item);
}

bool TradeInterestGoal::canUse()
{
    if (mCooldownTimer < mCooldownTicks)
    {
        ++mCooldownTimer;
        return false;
    }

    MerchantRecipeList* offers = mMerchant->getOffers(boost::shared_ptr<Player>());
    if (offers == NULL)
        return false;

    AABB* box = mMob->getBoundingBox()->grow(mWithinRadius, mWithinRadius, mWithinRadius);
    std::vector<boost::shared_ptr<Entity> >* players = mMob->mLevel->getEntitiesOfClass(typeid(Player), box);
    if (players != NULL)
    {
        std::sort(players->begin(), players->end(), TradeInterestDistanceSorter(mMob));
        for (std::vector<boost::shared_ptr<Entity> >::iterator it = players->begin(); it != players->end(); ++it)
        {
            boost::shared_ptr<Player> player = boost::static_pointer_cast<Player>(*it);
            not_null_ptr<ItemInstance> held = player->getMainHandItem();
            if (held->isEmpty() || !mMob->getSensing()->canSee(player))
                continue;

            for (MerchantRecipeList::iterator offer = offers->begin(); offer != offers->end(); ++offer)
            {
                if ((*offer)->getUses() >= (*offer)->getMaxUses())
                    continue;
                if ((*offer)->getTier() > mMerchant->getTradeTier())
                    continue;
                if (!sameItem(held, (*offer)->getBuyAItem()))
                    continue;

                mPlayer = player;
                setCarriedItem((*offer)->getSellItem());
                mSwitchTimer = 0;
                mRemoveTimer = 0;
                delete players;
                return true;
            }
        }
        delete players;
    }

    mCooldownTimer = 0;
    return false;
}

bool TradeInterestGoal::canContinueToUse()
{
    boost::shared_ptr<Player> player = mPlayer.lock();
    if (player == NULL || mInterestTimer > mInterestTicks)
        return false;

    bool lost = true;
    if (mMob->distanceTo(player) <= mWithinRadius)
        lost = !mMob->getSensing()->canSee(player);
    if (lost)
        return false;

    not_null_ptr<ItemInstance> held = player->getMainHandItem();
    if (held->isEmpty())
    {
        if (mRemoveTimer > mRemoveItemTicks)
            return false;
        ++mRemoveTimer;
        return true;
    }

    MerchantRecipeList* offers = mMerchant->getOffers(player);
    if (offers == NULL)
        return false;

    ++mInterestTimer;
    bool lookedAt = isLookedAtBy(player);
    if (sameItem(mCarriedItem, held) && mStillShowing)
    {
        mSwitchTimer = 0;
        if (lookedAt && mInterestTimer > mInterestTicksWhenLooking)
            mInterestTimer = mInterestTicksWhenLooking;
        return true;
    }

    ++mInterestTimer;
    mPlayerItem = held;

    not_null_ptr<ItemInstance> next = ItemInstance::EMPTY;
    not_null_ptr<ItemInstance> keep = ItemInstance::EMPTY;
    unsigned long long count = offers->size();
    for (unsigned long long i = 0; i < count; ++i)
    {
        MerchantRecipe* offer = mOfferCursor < offers->size() ? (*offers)[mOfferCursor] : NULL;
        if (offer != NULL && offer->getUses() < offer->getMaxUses() && offer->getTier() <= mMerchant->getTradeTier()
            && sameItem(mPlayerItem, offer->getBuyAItem()))
        {
            not_null_ptr<ItemInstance> sell = offer->getSellItem();
            if (lookedAt)
            {
                mSwitchTimer = 0;
                if (mInterestTimer > mInterestTicksWhenLooking)
                    mInterestTimer = mInterestTicksWhenLooking;
                next = sell;
                break;
            }
            if (!sameItem(mCarriedItem, sell) || mSwitchTimer < mSwitchTicks)
            {
                next = sell;
                ++mSwitchTimer;
                break;
            }
            keep = mCarriedItem;
        }
        mOfferCursor = (mOfferCursor + 1) % count;
    }

    if (!next->isEmpty())
    {
        if (!sameItem(mCarriedItem, next))
        {
            setCarriedItem(next);
            mSwitchTimer = 0;
        }
        mRemoveTimer = 0;
        mStillShowing = false;
        return true;
    }
    if (!keep->isEmpty())
    {
        mCarriedItem = keep;
        mStillShowing = true;
        return true;
    }
    if (mRemoveTimer <= mRemoveItemTicks)
    {
        ++mRemoveTimer;
        mStillShowing = false;
        return true;
    }
    return false;
}

bool TradeInterestGoal::isLookedAtBy(const boost::shared_ptr<Player>& player)
{
    Vec3* view = player->getViewVector(1.0f)->normalize();
    Vec3* centre = mMob->getBoundingBox()->getCenter();
    Vec3* toMob = Vec3::newTemp(centre->x - player->mXo, centre->y + 0.343 - (player->mYo + player->getEyeHeight()),
                                centre->z - player->mZo);
    double length = toMob->length();
    toMob = toMob->normalize();
    double dot = view->dot(toMob);
    if (dot > 1.0 - 0.02 / length)
        return mMob->canSee(player);
    return false;
}

void TradeInterestGoal::start()
{
    mActive = true;
    PathNavigation* navigation = mMob->getNavigation();
    if (navigation != NULL)
        navigation->stop();
    mMerchant->setInterested(true);
}

void TradeInterestGoal::stop()
{
    mPlayer.reset();
    mActive = false;
    mStillShowing = false;
    mCarriedItem = ItemInstance::EMPTY;
    mPlayerItem = ItemInstance::EMPTY;
    mMerchant->setInterested(false);
    mMob->setItemInHand(InteractionHand::eInteractionHand_MainHand, ItemInstance::EMPTY);
    mSwitchTimer = 0;
    mInterestTimer = 0;
    mCooldownTimer = 0;
}

void TradeInterestGoal::tick()
{
    boost::shared_ptr<Player> player = mPlayer.lock();
    if (player != NULL)
        mMob->getLookControl()->setLookAt(player, 60.0f, static_cast<float>(mMob->getMaxHeadXRot()));
}
