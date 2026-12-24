#ifndef GAME_ENTITY_AI_TRADEINTERESTGOAL_HPP
#define GAME_ENTITY_AI_TRADEINTERESTGOAL_HPP

#include <string>

#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

#include "game/entity/ai/Goal.hpp"
#include "game/item/not_null_ptr.hpp"

class ItemInstance;
class Merchant;
class Mob;
class Player;

class TradeInterestGoal : public Goal
{
public:
    TradeInterestGoal(Mob* mob, float withinRadius, float interestTime, float removeItemTime,
                      float carriedItemSwitchTime, float cooldown);
    virtual ~TradeInterestGoal();

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"TradeInterest"; }

private:
    bool isLookedAtBy(const boost::shared_ptr<Player>& player);
    void setCarriedItem(const not_null_ptr<ItemInstance>& item);

    Mob* mMob;
    Merchant* mMerchant;
    boost::weak_ptr<Player> mPlayer;
    bool mActive;
    bool mStillShowing;
    float mWithinRadius;
    unsigned long long mOfferCursor;
    not_null_ptr<ItemInstance> mCarriedItem;
    not_null_ptr<ItemInstance> mPlayerItem;
    unsigned long long mSwitchTimer;
    unsigned long long mRemoveTimer;
    unsigned long long mInterestTimer;
    unsigned long long mCooldownTimer;
    unsigned long long mInterestTicks;
    unsigned long long mInterestTicksWhenLooking;
    unsigned long long mRemoveItemTicks;
    unsigned long long mSwitchTicks;
    unsigned long long mCooldownTicks;
};

#endif
