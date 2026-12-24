#ifndef GAME_CORE_PILLAGER_HPP
#define GAME_CORE_PILLAGER_HPP

#include <string>
#include <boost/shared_ptr.hpp>

#include "game/entity/mob/Monster.hpp"
#include "game/entity/mob/RangedAttackMob.hpp"

class CompoundTag;
class DamageSource;
class DataFixerUpper;
class DifficultyInstance;
class Entity;
class DwellerComponent;
class Goal;
class Level;
class LivingEntity;
class MobGroupData;
class RaidConfiguration;
class ResourceLocation;
class SoundEvent;
template <class T> class EntityDataAccessor;

class Pillager : public Monster, public RangedAttackMob
{
public:
    explicit Pillager(Level* level);
    virtual ~Pillager();
    static Entity* create(Level* level);
    static void staticCtor();
    static void addDataWalkers(DataFixerUpper* fixer);

    bool isCaptain();
    void setCaptain(bool captain);

    virtual void registerGoals();
    virtual void registerAttributes();
    virtual void defineSynchedData();
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual void readAdditionalSaveData(CompoundTag* tag);
    virtual void onLoadedFromSave();
    virtual bool shouldTick();
    virtual void fireEvent(const std::wstring& event);
    virtual DwellerComponent* getDweller();
    virtual void die(const DamageSource* source);
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                           const std::wstring& reason);
    virtual void populateDefaultEquipmentSlots(const DifficultyInstance& difficulty);
    virtual void customServerAiStep();
    virtual int getChargeAmount();
    virtual void setChargeAmount(int chargeAmount);
    virtual void performRangedAttack(boost::shared_ptr<LivingEntity> target, float distanceFactor);
    virtual bool isAggressive();
    virtual void setAggressive(bool aggressive);
    virtual ResourceLocation* getDefaultLootTable();
    virtual ResourceLocation* getDefaultGearTable();
    virtual const SoundEvent* getAmbientSound();
    virtual const SoundEvent* getHurtSound(const DamageSource* source);
    virtual const SoundEvent* getDeathSound();
    virtual uint64_t GetType();

private:
    static const EntityDataAccessor<int>* DATA_CHARGE_AMOUNT;

    Goal* mMeleeGoal;
    Goal* mRangedGoal;
    bool mRangedGoalActive;
    RaidConfiguration* mRaidConfiguration;
};

#endif
