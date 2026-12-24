#include "game/entity/ai/ScaredGoal.hpp"

#include <boost/shared_ptr.hpp>

#include "game/client/audio/SoundEvents.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/Player.hpp"

ScaredGoal::ScaredGoal(Mob* mob, int soundInterval) : mMob(mob), mSoundInterval(soundInterval)
{
    setRequiredControlFlags(3);
}

bool ScaredGoal::canUse()
{
    if (mMob->getSharedFlag(Entity::FLAG_SITTING))
        return false;
    return mMob->mLevel->isThundering();
}

bool ScaredGoal::canContinueToUse()
{
    return mMob->mLevel->isThundering();
}

void ScaredGoal::start()
{
    mMob->setSharedFlag(Entity::FLAG_SCARED, true);
    if (mMob->getSharedFlag(Entity::FLAG_TRANSITION_SITTING))
        mMob->setSharedFlag(Entity::FLAG_SITTING, false);
    mMob->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
}

void ScaredGoal::stop()
{
    mMob->setSharedFlag(Entity::FLAG_SCARED, false);
    mMob->setSharedFlag(Entity::FLAG_SITTING, true);
    mMob->setSharedFlag(Entity::FLAG_TRANSITION_SITTING, true);
}

void ScaredGoal::tick()
{
    if (mSoundInterval <= 0)
        return;
    if (mMob->mLevel->mRandom->nextInt(mSoundInterval) != 0)
        return;

    float pitch = (mMob->mLevel->mRandom->nextFloat() - mMob->mLevel->mRandom->nextFloat()) * 0.2f + 1.0f;
    mMob->mLevel->playSound(boost::shared_ptr<Player>(), mMob->mX, mMob->mY, mMob->mZ,
                            SoundEvents::PANDA_WORRIED_AMBIENT, mMob->getSoundSource(), 1.0f, pitch, 16.0f);
}

std::wstring ScaredGoal::getName()
{
    return L"ScaredGoal";
}
