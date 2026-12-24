#ifndef GAME_ENTITY_AI_SNEEZEGOAL_HPP
#define GAME_ENTITY_AI_SNEEZEGOAL_HPP

#include "game/entity/ai/Goal.hpp"

class Mob;
class Random;
class ResourceLocation;
class SoundEvent;

class SneezeGoal : public Goal
{
public:
    SneezeGoal(Mob* mob, float cooldownSeconds, float probability, float dropItemChance, float prepareSeconds,
               float withinRadius, ResourceLocation* lootTable, const SoundEvent* sound, const SoundEvent* prepareSound,
               unsigned long long reactingType);
    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName();

private:
    bool reacts(Mob* other);

    int mCooldown;
    int mCooldownCounter;
    float mProbability;
    int mPrepareCounter;
    float mDropItemChance;
    ResourceLocation* mLootTable;
    const SoundEvent* mSound;
    const SoundEvent* mPrepareSound;
    float mPrepareSeconds;
    unsigned long long mReactingType;
    float mWithinRadius;
    Mob* mMob;
    Random* mRandom;
};

#endif
