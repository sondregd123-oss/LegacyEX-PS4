#ifndef GAME_CORE_WANDERINGTRADER_HPP
#define GAME_CORE_WANDERINGTRADER_HPP

#include <string>

#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

#include "game/core/InteractionHand.hpp"
#include "game/core/Merchant.hpp"
#include "game/entity/mob/Npc.hpp"
#include "game/entity/mob/PathfinderMob.hpp"
#include "game/item/not_null_ptr.hpp"
#include "game/world/block/BlockPos.hpp"

class AvoidEntityGoal;
class CompoundTag;
class DamageSource;
class DataFixerUpper;
class DifficultyInstance;
class Entity;
class EntityTooltipDataHolder;
class ItemInstance;
class Level;
class MerchantRecipe;
class MerchantRecipeList;
class MobGroupData;
class Player;
class Random;
class SoundEvent;

template <class T> class EntityDataAccessor;

class WanderingTrader : public PathfinderMob, public Npc, public Merchant
{
public:
    explicit WanderingTrader(Level* level);
    virtual ~WanderingTrader();
    static Entity* create(Level* level);
    static void staticCtor();
    static void addDataWalkers(DataFixerUpper* fixer);

    virtual uint64_t GetType();
    virtual void defineSynchedData();
    virtual void registerGoals();
    virtual void registerAttributes();
    virtual void tick();
    virtual bool hurt(const DamageSource* source, float damage);
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual void readAdditionalSaveData(CompoundTag* tag);
    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& holder);
    virtual void handleEntityEvent(unsigned char event, int data);
    virtual bool isDespawnProtected();
    virtual bool canBeLeashed(const boost::shared_ptr<Player>& player);
    virtual bool removeWhenFarAway();
    virtual void checkDespawn();
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                           const std::wstring& reason);
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand);
    virtual std::wstring getDisplayName();
    virtual const SoundEvent* getAmbientSound();
    virtual const SoundEvent* getHurtSound(const DamageSource* source);
    virtual const SoundEvent* getDeathSound();
    virtual void updateModelAnimation();
    virtual bool isUsingItemFlag();
    virtual void setUsingItemFlag(bool usingItem);

    virtual void setTradingPlayer(const boost::shared_ptr<Player>& player);
    virtual boost::shared_ptr<Player> getTradingPlayer();
    virtual MerchantRecipeList* getOffers(const boost::shared_ptr<Player>& player);
    virtual void overrideOffers(MerchantRecipeList* offers);
    virtual void notifyTrade(MerchantRecipe* recipe);
    virtual void notifyTradeUpdated(const not_null_ptr<ItemInstance>& item);
    virtual bool isAvailableToTrade();
    virtual Level* getLevel();
    virtual BlockPos getPosition();
    virtual void setInterested(bool interested);

    const SoundEvent* getDrinkingSound(const not_null_ptr<ItemInstance>& item);
    bool isTrading();
    void getRopeHoldPosition(float partialTick, double& x, double& y, double& z);
    void setDespawnFlag();

    static void addOffers(MerchantRecipeList* offers, Random* random);

    float mAnimation;

private:
    void spawnLlamas();
    void removeLlamas();
    bool isDrinkingCondition(bool night);
    static bool drinkInvisibilityByDay(Mob* mob);
    static bool drinkInvisibilityByNight(Mob* mob);

    static const EntityDataAccessor<bool>* DATA_TRADING;
    static const EntityDataAccessor<bool>* DATA_INTERESTED;
    static const EntityDataAccessor<bool>* DATA_USING_ITEM;

    AvoidEntityGoal* mAvoidGoal;
    boost::weak_ptr<Player> mTradingPlayer;
    MerchantRecipeList* mOffers;
    int mRecentlyHurtTicks;
    long long mDespawnTime;
    bool mDespawnFlag;
    bool mTradedEffect;
    int mLlamaSpawnCountdown;
};

#endif
