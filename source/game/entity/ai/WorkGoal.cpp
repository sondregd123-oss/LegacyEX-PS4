#include "game/entity/ai/WorkGoal.hpp"

#include "game/client/audio/SoundSource.hpp"
#include "game/core/EntityType.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/biome/Biome.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/VillageManager.hpp"
#include "game/world/generation/Villager.hpp"

WorkGoal::WorkGoal(Mob* mob, double speedModifier, const std::wstring& onArrival)
    : MoveToPOIGoal(mob, speedModifier, POIInstance::TYPE_JOB_SITE, 8.0f),
      mGoalCooldown(200),
      mCooldownTimer(0),
      mActiveTime(250),
      mWorkTicks(0),
      mSoundDelayMin(100),
      mSoundDelayMax(200),
      mSoundTimer(0),
      mSoundDelay(0),
      mCanWorkInRain(false),
      mJobSitePos(0, 0, 0),
      mHasRain(true),
      mRainCheckTimer(0),
      mWorkInRainTolerance(100),
      mOnArrival(onArrival),
      mHasWorked(false),
      mSound(NULL)
{
    setRequiredControlFlags(3);
}

bool WorkGoal::canUse()
{
    if (mCooldownTimer > 0 && --mCooldownTimer != 0)
        return false;
    if (!MoveToPOIGoal::canUse())
        return false;
    boost::shared_ptr<POIInstance> poi = getPOI(POIInstance::TYPE_JOB_SITE);
    if (poi == NULL)
        return false;
    mJobSitePos = poi->mPos;
    mHasRain = mMob->mLevel->getBiome(mJobSitePos)->hasRain();
    if (!mCanWorkInRain && isRainedOn())
        return false;
    mSound = poi->mSoundEvent;
    return true;
}

bool WorkGoal::canContinueToUse()
{
    if (!BaseMoveToGoal::canContinueToUse())
        return false;
    int timeLeft = mActiveTime - mWorkTicks;
    if (timeLeft < 0 && mActiveTime > 0)
        return false;
    if (mCanWorkInRain)
        return true;
    if (mRainCheckTimer++ < 10)
        return true;
    mRainCheckTimer = 0;
    if (mWorkInRainTolerance >= 0 && timeLeft <= mWorkInRainTolerance)
        return true;
    return !isRainedOn();
}

void WorkGoal::start()
{
    BaseMoveToGoal::start();
    mCooldownTimer = 0;
    mWorkTicks = 0;
    mSoundTimer = 0;
    mSoundDelay = mSoundDelayMin + mMob->getRandom()->nextInt(mSoundDelayMax - mSoundDelayMin);
}

void WorkGoal::stop()
{
    PathNavigation* navigation = mMob->getNavigation();
    if (navigation != NULL)
        navigation->stop();
    mSoundTimer = 0;
    mCooldownTimer = mGoalCooldown;
    mJobSitePos = BlockPos(0, 0, 0);
    mSound = NULL;
    mRainCheckTimer = 0;
    MoveToPOIGoal::stop();
    if (mHasWorked && mMob->GetType() == EntityType::VILLAGER)
        static_cast<Villager*>(mMob)->resupplyTrades();
    mMob->getLookControl()->setLookRotation(Vec3::newTemp(0.0, mMob->getLookAngle()->y, 0.0), 30.0f, 150.0f);
}

void WorkGoal::tick()
{
    mMob->getLookControl()->setLookAt(static_cast<double>(mJobSitePos.x) + 0.5,
                                      static_cast<double>(mJobSitePos.y + 1) + 0.5,
                                      static_cast<double>(mJobSitePos.z) + 0.5, 30.0f, 30.0f);
    MoveToPOIGoal::tick();
    if (!hasReachedTarget())
        return;
    if (mSoundTimer > mSoundDelay)
    {
        mSoundDelay = mSoundDelayMin + mMob->getRandom()->nextInt(mSoundDelayMax - mSoundDelayMin);
        mSoundTimer = 0;
        if (mSound != NULL)
            mMob->mLevel->playSound(boost::shared_ptr<Player>(), mJobSitePos, mSound, SoundSource::eSoundSource_Blocks,
                                    1.0f, 1.0f, 16.0f);
    }
    ++mSoundTimer;
    ++mWorkTicks;
    mHasWorked = true;
}

bool WorkGoal::isRainedOn()
{
    Level* level = mMob->mLevel;
    return mHasRain && level->isRaining() && level->canSeeSky(mJobSitePos);
}
