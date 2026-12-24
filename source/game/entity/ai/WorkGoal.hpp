#ifndef GAME_ENTITY_AI_WORKGOAL_HPP
#define GAME_ENTITY_AI_WORKGOAL_HPP

#include <string>

#include "game/entity/ai/MoveToPOIGoal.hpp"

class SoundEvent;

class WorkGoal : public MoveToPOIGoal
{
public:
    WorkGoal(Mob* mob, double speedModifier, const std::wstring& onArrival);
    virtual ~WorkGoal() {}

    virtual bool canUse();
    virtual bool canContinueToUse();
    virtual void start();
    virtual void stop();
    virtual void tick();
    virtual std::wstring getName() { return L"Work"; }

private:
    bool isRainedOn();

    int mGoalCooldown;
    int mCooldownTimer;
    int mActiveTime;
    int mWorkTicks;
    int mSoundDelayMin;
    int mSoundDelayMax;
    int mSoundTimer;
    int mSoundDelay;
    bool mCanWorkInRain;
    BlockPos mJobSitePos;
    bool mHasRain;
    int mRainCheckTimer;
    int mWorkInRainTolerance;
    std::wstring mOnArrival;
    bool mHasWorked;
    SoundEvent* mSound;
};

#endif
