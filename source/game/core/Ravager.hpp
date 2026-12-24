#ifndef GAME_CORE_RAVAGER_HPP
#define GAME_CORE_RAVAGER_HPP

#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/entity/mob/Monster.hpp"

class Block;
class BlockPos;
class CompoundTag;
class DamageSource;
class DataFixerUpper;
class DifficultyInstance;
class DwellerComponent;
class Entity;
class Goal;
class Level;
class LivingEntity;
class MobGroupData;
class RaidConfiguration;
class ResourceLocation;
class SoundEvent;

class Ravager : public Monster
{
public:
    explicit Ravager(Level* level);
    virtual ~Ravager();
    static Entity* create(Level* level);
    static void addDataWalkers(DataFixerUpper* fixer);

    virtual void registerGoals();
    virtual void registerAttributes();
    virtual void addAdditonalSaveData(CompoundTag* tag);
    virtual void readAdditionalSaveData(CompoundTag* tag);
    virtual void onLoadedFromSave();
    virtual bool shouldTick();
    virtual DwellerComponent* getDweller();
    virtual MobGroupData* finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                           const std::wstring& reason);
    virtual void fireEvent(const std::wstring& event);
    virtual void tick();
    virtual void customServerAiStep();
    virtual void blockedByShield(boost::shared_ptr<LivingEntity> blocker);
    virtual bool doHurtTarget(boost::shared_ptr<Entity> target);
    virtual void positionRider(const boost::shared_ptr<Entity>& passenger);
    virtual double getRideHeight();
    virtual bool canAddPassenger(boost::shared_ptr<Entity> passenger);
    virtual void playStepSound(const BlockPos& pos, Block* block);
    virtual ResourceLocation* getDefaultLootTable();
    virtual ResourceLocation* getDefaultGearTable();
    virtual const SoundEvent* getAmbientSound();
    virtual const SoundEvent* getHurtSound(const DamageSource* source);
    virtual const SoundEvent* getDeathSound();
    virtual uint64_t GetType();

    virtual bool canBreak(Block* block);

    float mAnimTime;
    float mAnimLast;

private:
    void applyEvent(const std::wstring& event);
    void addHostile();
    void removeHostile();
    void addRaidConfiguration();
    void spawnRider(unsigned long long type, const std::wstring& event, bool captain);

    int mStunTick;
    RaidConfiguration* mRaidConfiguration;
    bool mHostile;
    bool mRoaring;
    std::vector<Goal*> mHostileGoals;
    std::vector<int> mHostileGoalPriorities;
    std::vector<Goal*> mHostileTargets;
    std::vector<int> mHostileTargetPriorities;
    Goal* mRoarGoal;
    std::vector<std::wstring> mPendingEvents;
};

#endif
