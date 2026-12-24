#ifndef GAME_ENTITY_AI_SLEEPGOAL_HPP
#define GAME_ENTITY_AI_SLEEPGOAL_HPP

#include "game/entity/ai/MoveToPOIGoal.hpp"

class SleepGoal : public MoveToPOIGoal
{
public:
    SleepGoal(Mob* mob, double speedModifier, float sleepColliderHeight, float sleepColliderWidth, float sleepYOffset,
              float timeoutCooldown);
    virtual ~SleepGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"Sleep"; }
    virtual int getRepathTime();

private:
    void wakeUp();
    void findWakePos();
    bool canStandAt(const BlockPos& pos, int height);
    bool isSleeping();
    void setSleeping(bool sleeping);

    BlockPos mBedPos;
    double mSleepX;
    double mSleepY;
    double mSleepZ;
    double mWakeX;
    double mWakeY;
    double mWakeZ;
    float mSleepYRot;
    float mSleepYOffset;
    float mSleepColliderHeight;
    float mSleepColliderWidth;
    float mWakeWidth;
    float mWakeHeight;
    unsigned long long mCooldown;
    unsigned long long mCooldownTimer;
    bool mTimedOut;
    bool mInterrupted;
};

#endif
