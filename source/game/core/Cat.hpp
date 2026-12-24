#ifndef GAME_CORE_CAT_HPP
#define GAME_CORE_CAT_HPP

#include <string>
#include <boost/shared_ptr.hpp>

#include "game/entity/mob/TamableAnimal.hpp"
#include "game/core/InteractionHand.hpp"

class AgableMob;
class AvoidEntityGoal;
class CompoundTag;
class DamageSource;
class DataFixerUpper;
class DifficultyInstance;
class DropItemForGoal;
class DwellerComponent;
class DyeColor;
class Entity;
class EntityTooltipDataHolder;
class ItemInstance;
class Level;
class MobGroupData;
class Player;
class SoundEvent;
class TemptGoal;
template <class T> class EntityDataAccessor;

class Cat : public TamableAnimal
{
public:
    static const int TYPE_WHITE = 0;
    static const int TYPE_TUXEDO = 1;
    static const int TYPE_RED_TABBY = 2;
    static const int TYPE_SIAMESE = 3;
    static const int TYPE_BRITISH_SHORTHAIR = 4;
    static const int TYPE_CALICO = 5;
    static const int TYPE_PERSIAN = 6;
    static const int TYPE_RAGDOLL = 7;
    static const int TYPE_TABBY = 8;
    static const int TYPE_ALL_BLACK = 9;
    static const int TYPE_JELLIE = 10;
    static const int TYPE_COUNT = 11;

    Cat(Level* level);
    virtual ~Cat();
    static Entity* create(Level* level);
    static void staticCtor();
    static void addDataWalkers(DataFixerUpper* fixer);

    bool isSittingOnBlock();
    void setSittingOnBlock(bool sitting);
    const DyeColor* getCollarColor();
    void setCollarColor(const DyeColor* color);
    float getLieDownAmount(float partialTicks);
    float getRelaxStateOneAmount(float partialTicks);

    virtual void registerGoals();
    virtual void defineSynchedData();
    virtual void aiStep();
    virtual void customServerAiStep();
    virtual bool removeWhenFarAway();
    virtual void registerAttributes();
    virtual void causeFallDamage(float fallDistance, float damageMultiplier);
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual void readAdditionalSaveData(CompoundTag* tag);
    virtual const SoundEvent* getAmbientSound();
    virtual const SoundEvent* getHurtSound(const DamageSource* source);
    virtual const SoundEvent* getDeathSound();
    virtual const SoundEvent* getEatingSound();
    virtual float getSoundVolume();
    virtual bool doHurtTarget(boost::shared_ptr<Entity> target);
    virtual bool hurt(const DamageSource* source, float damage);
    virtual ResourceLocation* getDefaultLootTable();
    virtual bool mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand);
    virtual boost::shared_ptr<AgableMob> getBreedOffspring(boost::shared_ptr<AgableMob> partner);
    virtual bool isFood(const not_null_ptr<ItemInstance>& item);
    virtual bool canMate(const boost::shared_ptr<Animal>& other);
    virtual int getCatType();
    virtual void setCatType(int catType);
    virtual bool checkSpawnRules();
    virtual bool checkSpawnObstruction();
    virtual std::wstring getName();
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                           const std::wstring& dataString);
    virtual void positionRider(const boost::shared_ptr<Entity>& passenger);
    virtual unsigned int GetInteractTooltip(const EntityTooltipDataHolder& tooltipData);
    virtual void reassessTameGoals();
    virtual uint64_t GetType();
#ifdef MINECRAFT_PC
    virtual DwellerComponent* getDweller();
    void addGiftGoal();
#endif

private:
#ifdef MINECRAFT_PC
    DwellerComponent* mDweller;
    DropItemForGoal* mGiftGoal;
#endif
    static const EntityDataAccessor<int>* DATA_CAT_TYPE;
    static const EntityDataAccessor<bool>* DATA_IS_TEMPTED;
    static const EntityDataAccessor<int>* DATA_COLLAR_COLOR;
    AvoidEntityGoal* mAvoidPlayersGoal;
    TemptGoal* mTemptGoal;
    float mLieDownAmount;
    float mLieDownAmountO;
    float mRelaxStateOneAmount;
    float mRelaxStateOneAmountO;
};

#endif
