#ifndef GAME_WORLD_GENERATION_VILLAGER_HPP
#define GAME_WORLD_GENERATION_VILLAGER_HPP

#include <string>
#include <vector>
#include <boost/shared_ptr.hpp>
#include <boost/weak_ptr.hpp>

#include "game/core/MapDecoration.hpp"
#include "game/core/Merchant.hpp"
#include "game/entity/mob/AgableMob.hpp"
#include "game/entity/mob/MobGroupData.hpp"
#include "game/entity/mob/Npc.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/not_null_ptr.hpp"
#include "game/world/biome/arrayWithLength.hpp"
#include "game/world/block/BlockPos.hpp"

class CompoundTag;
class DataFixerUpper;
class DamageSource;
class DifficultyInstance;
class DwellerComponent;
class Entity;
class EntityTooltipDataHolder;
class Goal;
class Item;
class ItemEntity;
class Level;
class LightningBolt;
class LivingEntity;
class MerchantRecipe;
class MerchantRecipeList;
class MobGroupData;
class ParticleType;
class RaidComponent;
class ScheduleComponent;
class Player;
class Random;
class SimpleContainer;
class SoundEvent;
class Village;

template <class T> class EntityDataAccessor;

class Villager : public AgableMob, public Npc, public Merchant
{
public:
    class SpawningData : public MobGroupData
    {
    public:
        SpawningData(bool baby, bool jobless, int villageType);

        bool mBaby;
        bool mJobless;
        int mVillageType;
    };

    class PriceRange
    {
    public:
        PriceRange();
        PriceRange(int min, int max);
        int getValue(Random* random);

    private:
        int mMin;
        int mMax;
    };

    class ItemListing
    {
    public:
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random) = 0;
    };

    class EmeraldForItems : public ItemListing
    {
    public:
        EmeraldForItems(Item* item, PriceRange price);
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random);

    private:
        Item* mItem;
        PriceRange mPrice;
    };

    class ItemForEmeralds : public ItemListing
    {
    public:
        ItemForEmeralds(Item* item, const PriceRange& price);
        ItemForEmeralds(const ItemInstance& item, const PriceRange& price);
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random);

    private:
        ItemInstance mItem;
        PriceRange mPrice;
    };

    class EnchantedItemForEmeralds : public ItemListing
    {
    public:
        EnchantedItemForEmeralds(Item* item, const PriceRange& price);
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random);

    private:
        ItemInstance mItem;
        PriceRange mPrice;
    };

    class ItemAndEmeraldToItem : public ItemListing
    {
    public:
        ItemAndEmeraldToItem(Item* firstItem, const PriceRange& firstPrice, Item* secondItem,
                             const PriceRange& secondPrice);
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random);

    private:
        ItemInstance mFirstItem;
        PriceRange mFirstPrice;
        ItemInstance mSecondItem;
        PriceRange mSecondPrice;
    };

    class EnchantBookForEmeralds : public ItemListing
    {
    public:
        EnchantBookForEmeralds();
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random);
    };

    class TreasureMapForEmeralds : public ItemListing
    {
    public:
        TreasureMapForEmeralds(const PriceRange& price, std::wstring name, const MapDecoration::Type* icon);
        virtual void addMerchantRecipe(boost::shared_ptr<Merchant> merchant, MerchantRecipeList* recipes,
                                       Random* random);

    private:
        PriceRange mPrice;
        std::wstring mName;
        const MapDecoration::Type* mIcon;
    };

    enum EProfession
    {
        PROFESSION_ARMORER = 0,
        PROFESSION_BUTCHER,
        PROFESSION_CARTOGRAPHER,
        PROFESSION_CLERIC,
        PROFESSION_FARMER,
        PROFESSION_FISHERMAN,
        PROFESSION_FLETCHER,
        PROFESSION_LEATHERWORKER,
        PROFESSION_LIBRARIAN,
        PROFESSION_NITWIT,
        PROFESSION_SHEPHERD,
        PROFESSION_MASON,
        PROFESSION_TOOLSMITH,
        PROFESSION_WEAPONSMITH,
        PROFESSION_UNSKILLED,
        PROFESSION_COUNT
    };

    enum EBiome
    {
        BIOME_TAIGA = 0,
        BIOME_SWAMP,
        BIOME_SNOW,
        BIOME_SAVANNA,
        BIOME_PLAINS,
        BIOME_JUNGLE,
        BIOME_DESERT,
        BIOME_COUNT
    };

    static const int SKIN_COUNT = 6;

    Villager(Level* level);
    Villager(Level* level, int profession);
    virtual ~Villager();

    static Entity* create(Level* level);
    static void staticCtor();
    static void addDataWalkers(DataFixerUpper* fixer);

    void _init(int profession);

    int getProfession();
    void setProfession(int profession);
    unsigned int getCareer();
    void setCareer(int career);
    unsigned int getTrading();
    void setTrading(int trading);
    bool isTrading();
    void increaseMerchantCareer();
    void setRewardPlayersInVillage();
    bool countFood(int multiplier);
    bool hasExcessFood();
    bool wantsMoreFood();
    bool hasEnoughFoodToBreed();
    bool isWillingToBreed(bool consumeFood);
    void setWillingToBreed(bool willing);
    bool isInLove();
    void setInLove(bool inLove);
    bool isChasing();
    void setChasing(bool chasing);
    bool wantsItem(Item* item);
    bool hasFarmSeeds();
    SimpleContainer* getInventory();
    void addParticlesAroundSelf(const ParticleType* particle);
    MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data, bool randomProfession,
                                   const std::wstring& dataString);

    virtual uint64_t GetType();
    virtual void defineSynchedData();
    virtual bool hurt(const DamageSource* source, float damage);
    virtual void readAdditionalSaveData(CompoundTag* tag);
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& holder);
    virtual bool HideUseTooltips();
    virtual void handleEntityEvent(unsigned char event, int data);
    virtual void thunderHit(const LightningBolt* lightningBolt);
    virtual std::wstring getDisplayName();
    virtual float getEyeHeight();
    virtual bool setSlot(int slot, const not_null_ptr<ItemInstance>& item);
    virtual bool canBeLeashed(const boost::shared_ptr<Player>& player);
    virtual void registerAttributes();
    virtual void setLastHurtByMob(boost::shared_ptr<LivingEntity> attacker);
    virtual void die(const DamageSource* source);
    virtual const SoundEvent* getHurtSound(const DamageSource* source);
    virtual const SoundEvent* getDeathSound();
    virtual void registerGoals();
    virtual const SoundEvent* getAmbientSound();
    virtual ResourceLocation* getDefaultLootTable();
    virtual void pickUpItem(boost::shared_ptr<ItemEntity> itemEntity);
    virtual bool removeWhenFarAway();
    virtual void customServerAiStep();
    virtual void tick();
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                           const std::wstring& dataString);
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand);
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob> partner);
    virtual void grewUp();
    virtual void loadPersonalAiGoals();

    virtual void setTradingPlayer(const boost::shared_ptr<Player>& player);
    virtual boost::shared_ptr<Player> getTradingPlayer();
    virtual void notifyTrade(MerchantRecipe* recipe);
    virtual void notifyTradeUpdated(const not_null_ptr<ItemInstance>& item);
    virtual MerchantRecipeList* getOffers(const boost::shared_ptr<Player>& player);
    virtual Level* getLevel();
    virtual BlockPos getPosition();
    virtual void overrideOffers(MerchantRecipeList* offers);
    virtual bool isAvailableToTrade();

    static bool useTradeTiers();
    int getSkinId();
    int getBiomeId();
    int getVillagerProfession();
    const wchar_t* getVillagerProfessionName();
    virtual bool hasTradeTiers();
    virtual int getTradeTier();
    virtual int getTradeExperience();
    virtual bool usesSecondRequest();
    virtual float getTradeProgress();
    virtual void fireEvent(const std::wstring& event);
    virtual DwellerComponent* getDweller();
    void resupplyTrades();
    virtual void setInterested(bool interested);
    virtual void updateModelAnimation();
    float getInterestAnimation();
    int getLevelBadge();
    void setVillagerData(int profession, int biome, int skin);
    virtual bool isSleeping();
    void setSleeping(bool sleeping);
    const std::wstring& getLovePartner();
    void setLovePartner(const std::wstring& id);
    bool hasLovePartner();
    boost::shared_ptr<Entity> getLovePartnerEntity();
    bool isLover();
    void setLover(bool lover);
    void stopAllGoals();
    void eatFoodToBreed();
    void finalizeBabySpawn(const DifficultyInstance& difficulty);
    virtual RaidComponent* getRaidComponent();
    virtual bool hasShareables();
    virtual bool wantsShareable(const not_null_ptr<ItemInstance>& item);

private:
    static const EntityDataAccessor<int>* DATA_SKIN_ID;
    static const EntityDataAccessor<int>* DATA_BIOME_ID;
    static const EntityDataAccessor<int>* DATA_R11_PROFESSION;
    static const EntityDataAccessor<int>* DATA_TRADE_TIER;
    static const EntityDataAccessor<int>* DATA_TRADE_XP;
    static const EntityDataAccessor<bool>* DATA_INTERESTED;
    static const EntityDataAccessor<bool>* DATA_SLEEPING;

    enum EGroup
    {
        GROUP_PROFESSION = 0,
        GROUP_PREFER = GROUP_PROFESSION + PROFESSION_COUNT,
        GROUP_BABY = GROUP_PREFER + PROFESSION_COUNT,
        GROUP_ADULT,
        GROUP_WORK_SCHEDULE,
        GROUP_BASIC_SCHEDULE,
        GROUP_CHILD_SCHEDULE,
        GROUP_JOBLESS_SCHEDULE,
        GROUP_FISHER_SCHEDULE,
        GROUP_LIBRARIAN_SCHEDULE,
        GROUP_FARMER_SCHEDULE,
        GROUP_WORK_VILLAGER,
        GROUP_WORK_FISHER,
        GROUP_WORK_FARMER,
        GROUP_WORK_LIBRARIAN,
        GROUP_PLAY,
        GROUP_GATHER,
        GROUP_HOME,
        GROUP_BED,
        GROUP_WANDER,
        GROUP_BEHAVIOR_PEASANT,
        GROUP_BEHAVIOR_NON_PEASANT,
        GROUP_TRADE_COMPONENTS,
        GROUP_JOB_SPECIFIC_GOALS,
        GROUP_COUNT
    };

    struct GroupGoal
    {
        int mPriority;
        Goal* mGoal;
    };

    struct ShareableItem
    {
        Item* mItem;
        int mWantAmount;
        int mSurplusAmount;
        Item* mCraftInto;
    };

    void registerGoals114();
    void addGroupGoal(int group, int priority, Goal* goal);
    void addGroupShareable(int group, Item* item, int wantAmount, int surplusAmount, Item* craftInto);
    void addGroupSchedule(int group, const int* times, const wchar_t* const* events, int count);
    void addGroup(int group);
    void removeGroup(int group);
    void changeGroups(const int* removes, const int* adds);
    bool fireGroupEvent(const std::wstring& event);
    void fireLoadEvents();
    void readOffers(CompoundTag* tag);

    std::vector<GroupGoal> mGroupGoals[GROUP_COUNT];
    ScheduleComponent* mGroupSchedules[GROUP_COUNT];
    ScheduleComponent* mSchedule;
    unsigned long long mGroups;
    std::vector<ShareableItem> mGroupShareables[GROUP_COUNT];
    const std::vector<ShareableItem>* mShareables;

    void setVillagerProfession(int profession);
    void setBiomeFromLevel();
    void setBiomeFromVillageType(int villageType);
    void finalizeVillagerSpawn(const SpawningData* data);
    void fireSpawnEvents();
    void addOffers114();
    void notifyTrade114(MerchantRecipe* recipe);
    void readAdditionalSaveData114(CompoundTag* tag);
    void addAdditionalSaveData114(CompoundTag* tag);
    void setSpawnPreferredProfession(int profession);

    DwellerComponent* mDweller;
    RaidComponent* mRaid;
    float mInterestAnimation;
    std::wstring mLovePartner;
    bool mLover;

    static const EntityDataAccessor<int>* DATA_PROFESSION;
    static const EntityDataAccessor<int>* DATA_CAREER;
    static const EntityDataAccessor<int>* DATA_TRADING;
    static std::vector<std::vector<std::vector<arrayWithLength<ItemListing*> > > > sTrades;

    int mRandomTickDivider;
    bool mInLove;
    bool mChasing;
    boost::weak_ptr<Village> mVillage;
    boost::weak_ptr<Player> mTradingPlayer;
    MerchantRecipeList* mOffers;
    int mTimeUntilReset;
    bool mNeedsInitialization;
    bool mWillingToBreed;
    int mRiches;
    std::wstring mLastTradedPlayerName;
    int mCareerLevel;
    bool mRewardPlayersInVillage;
    bool mAdditionalTasksSet;
    SimpleContainer* mInventory;
};

#endif
