#ifndef GAME_CORE_PANDA_HPP
#define GAME_CORE_PANDA_HPP

#include <string>
#include <vector>
#include <boost/shared_ptr.hpp>

#include "game/entity/ai/HurtByTargetGoal.hpp"
#include "game/entity/ai/MeleeAttackGoal.hpp"
#include "game/entity/ai/PanicGoal.hpp"
#include "game/entity/mob/Animal.hpp"
#include "game/core/InteractionHand.hpp"

class AgableMob;
class CompoundTag;
class DamageSource;
class DataFixerUpper;
class Entity;
class EntityTooltipDataHolder;
class Goal;
class ItemEntity;
class ItemInstance;
class Level;
class Player;
class SoundEvent;
template <class T> class EntityDataAccessor;

class Panda : public Animal
{
public:
    static const int VARIANT_NORMAL = 0;
    static const int VARIANT_LAZY = 1;
    static const int VARIANT_WORRIED = 2;
    static const int VARIANT_PLAYFUL = 3;
    static const int VARIANT_BROWN = 4;
    static const int VARIANT_WEAK = 5;
    static const int VARIANT_AGGRESSIVE = 6;
    static const int VARIANT_COUNT = 7;

    class PandaPanicGoal : public PanicGoal
    {
    public:
        PandaPanicGoal(Panda* panda, double speedModifier);
        virtual bool canUse();

    private:
        Panda* mPanda;
    };

    class PandaMeleeAttackGoal : public MeleeAttackGoal
    {
    public:
        PandaMeleeAttackGoal(Panda* panda, double speedModifier, bool followingTargetEvenIfNotSeen);
        virtual bool canUse();
        virtual void checkAndPerformAttack(boost::shared_ptr<LivingEntity> target, double distance);
        virtual double getAttackReachSqr(boost::shared_ptr<LivingEntity> target);

    private:
        Panda* mPanda;
    };

    class PandaHurtByOtherGoal : public HurtByTargetGoal
    {
    public:
        PandaHurtByOtherGoal(Panda* panda);
        virtual void alertOther(boost::shared_ptr<PathfinderMob> mob, boost::shared_ptr<LivingEntity> target);
    };

    Panda(Level* level, bool newSpawn = true);
    virtual ~Panda();
    static Entity* create(Level* level);
    static void staticCtor();
    static void addDataWalkers(DataFixerUpper* fixer);

    int getVariant();
    void setVariant(int variant);
    int getEatCounter();
    void setEatCounter(int eatCounter);
    int getRollCounter();
    int getSneezeCounter();
    float getSitAmount(float partialTicks);
    float getLieOnBackAmount(float partialTicks);
    float getRollAmount(float partialTicks);
    void triggerGroup(const std::wstring& name);

    virtual void tick();
    virtual void registerGoals();
    virtual void defineSynchedData();
    virtual void registerAttributes();
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual void readAdditionalSaveData(CompoundTag* tag);
    virtual bool hurt(const DamageSource* source, float damage);
    virtual bool doHurtTarget(boost::shared_ptr<Entity> target);
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand);
    virtual void pickUpItem(boost::shared_ptr<ItemEntity> itemEntity);
    virtual void handleEntityEvent(unsigned char event, int data);
    virtual void spawnEatParticles(const ItemInstance& itemInstance, int count);
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob> partner);
    virtual bool isFood(const not_null_ptr<ItemInstance>& item);
    virtual void grewUp();
    virtual bool canBeLeashed(const boost::shared_ptr<Player>& player);
    virtual int getExperienceReward(boost::shared_ptr<Player> player);
    virtual double getRideHeight();
    virtual float getWaterSlowDown();
    virtual const SoundEvent* getAmbientSound();
    virtual const SoundEvent* getHurtSound(const DamageSource* source);
    virtual const SoundEvent* getDeathSound();
    virtual const SoundEvent* getEatingSound();
    virtual void playStepSound(const BlockPos& pos, Block* block);
    virtual ResourceLocation* getDefaultLootTable();
    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& tooltipData);
    virtual uint64_t GetType();

private:
    struct GoalGroup
    {
        std::wstring mName;
        int mVariant;
        std::vector<std::pair<Goal*, int> > mAdd;
        std::vector<Goal*> mRemove;
    };

    struct Gene
    {
        int mMainAllele;
        int mHiddenAllele;
    };

    void addGoalGroup(const std::wstring& name, int variant, const std::vector<std::pair<Goal*, int> >& add,
                      const std::vector<Goal*>& remove);
    void rollGenes();
    void inheritGenes(Panda* parentA, Panda* parentB);
    void applyGenes();
    void updateSitAmount();
    void stopSitTransition(bool keepTransition);
    void updateLieOnBackAmount();
    void refreshAgeGroup();
    bool hasBambooNearby();

    static const EntityDataAccessor<int>* DATA_VARIANT;
    static const EntityDataAccessor<float>* DATA_SIT_AMOUNT;
    static const EntityDataAccessor<float>* DATA_SIT_AMOUNT_O;
    static const EntityDataAccessor<int>* DATA_EAT_COUNTER;
    static const EntityDataAccessor<float>* DATA_LIE_ON_BACK_AMOUNT;
    static const EntityDataAccessor<float>* DATA_LIE_ON_BACK_AMOUNT_O;

    std::vector<GoalGroup> mGoalGroups;
    std::vector<Goal*> mOwnedGoals;
    std::vector<Gene> mGenes;
    float mPanicSpeed;
    float mLazyPanicSpeed;
    float mRollAmount;
    float mRollAmountO;
    int mRollCounter;
    int mSneezeCounter;
    bool mSitTransitionEnded;
    bool mSitTransitioning;
    bool mAgeGroupDirty;
    Goal* mPanicGoal;
    Goal* mLazyPanicGoal;
    Goal* mWeakSneezeGoal;
    Goal* mFollowParentGoal;
    Goal* mBabySneezeGoal;
    Goal* mPlayfulRollGoal;
    Goal* mBabyRollGoal;
    Goal* mLayDownGoal;
    Goal* mLazySitGoal;
    Goal* mLazySnackGoal;
    Goal* mBreedGoal;
    Goal* mMeleeAttackGoal;
    Goal* mScaredGoal;
    Goal* mAvoidPlayersGoal;
};

#endif
