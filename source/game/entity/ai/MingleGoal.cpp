#include "game/entity/ai/MingleGoal.hpp"

#include <vector>

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/Path.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/VillageManager.hpp"

MingleGoal::MingleGoal(Mob* mob, int duration, int cooldown, float speedModifier, float mingleDistance,
                       const std::type_info& partnerType)
    : MoveToPOIGoal(mob, static_cast<double>(speedModifier), POIInstance::TYPE_MEETING, 8.0f),
      mCooldownTimer(0),
      mCooldown(cooldown * 20),
      mDurationTimer(0),
      mDuration(duration * 20),
      mSearchTimer(0),
      mSearchTime(cooldown * 20),
      mSoundInterval(100),
      mPartnerType(partnerType),
      mMingleDistanceSq(mingleDistance * mingleDistance)
{
    setRequiredControlFlags(3);
    mRejectPartialPaths = false;
}

MingleComponent* MingleGoal::getComponent(Mob* mob)
{
    if (mob->mMingle == NULL)
        mob->mMingle = new MingleComponent();
    return mob->mMingle;
}

bool MingleGoal::canUse()
{
    if (mCooldownTimer++ < mCooldown)
        return false;
    return MoveToPOIGoal::canUse();
}

bool MingleGoal::canContinueToUse()
{
    if (mDurationTimer <= 0 || !BaseMoveToGoal::canContinueToUse())
        return false;
    MingleComponent* component = getComponent(mMob);
    switch (component->mState)
    {
    case MingleComponent::STATE_GO_TO_MEETING:
        return !hasReachedTarget();
    case MingleComponent::STATE_FIND_PARTNER:
        return true;
    case MingleComponent::STATE_APPROACH_PARTNER:
        return checkPartner(MingleComponent::STATE_WAIT_FOR_PARTNER, component, false);
    case MingleComponent::STATE_WAIT_FOR_PARTNER:
        return checkPartner(MingleComponent::STATE_APPROACH_PARTNER, component, false);
    case MingleComponent::STATE_MINGLE:
        return checkPartner(MingleComponent::STATE_MINGLE, component, true);
    }
    return false;
}

void MingleGoal::start()
{
    BaseMoveToGoal::start();
    getComponent(mMob)->mState = MingleComponent::STATE_GO_TO_MEETING;
    mDurationTimer = mDuration;
    mSearchTimer = mSearchTime;
    mSoundInterval = 50 + mMob->mLevel->mRandom->nextInt(50);
}

void MingleGoal::stop()
{
    MingleComponent* component = getComponent(mMob);
    boost::shared_ptr<Mob> partner = findPartner(component);
    if (partner != NULL && partner->mMingle != NULL)
        resetComponent(partner->mMingle);
    if (component->mState == MingleComponent::STATE_FIND_PARTNER)
        component->mPreviousPartnerId = L"";
    resetComponent(component);
    mCooldownTimer = 0;
    MoveToPOIGoal::stop();
}

void MingleGoal::tick()
{
    MoveToPOIGoal::tick();
    MingleComponent* component = getComponent(mMob);
    switch (component->mState)
    {
    case MingleComponent::STATE_GO_TO_MEETING:
        if (hasReachedTarget())
        {
            component->mState = MingleComponent::STATE_FIND_PARTNER;
            mMob->getNavigation()->stop();
        }
        break;
    case MingleComponent::STATE_FIND_PARTNER:
        if (mSearchTimer <= 0)
        {
            component->mState = MingleComponent::STATE_GO_TO_MEETING;
            break;
        }
        --mSearchTimer;
        searchForPartner(component->mPreviousPartnerId);
        break;
    case MingleComponent::STATE_APPROACH_PARTNER:
        approachPartner(component);
        break;
    case MingleComponent::STATE_WAIT_FOR_PARTNER:
        waitForPartner(component);
        break;
    case MingleComponent::STATE_MINGLE:
        mingle(component);
        break;
    }
}

boost::shared_ptr<Mob> MingleGoal::findPartner(MingleComponent* component)
{
    ServerLevel* level = dynamic_cast<ServerLevel*>(mMob->mLevel);
    if (level == NULL || component->mPartnerId.empty())
        return boost::shared_ptr<Mob>();
    return boost::dynamic_pointer_cast<Mob>(level->getEntityByUUID(component->mPartnerId));
}

bool MingleGoal::checkPartner(int expectedState, MingleComponent* component, bool checkDistance)
{
    boost::shared_ptr<Mob> partner = findPartner(component);
    if (partner == NULL || partner->mMingle == NULL)
        return false;
    MingleComponent* partnerComponent = partner->mMingle;
    if (partnerComponent->mPartnerId != mMob->getUUID())
        return false;
    if (partnerComponent->mState != expectedState)
        return false;
    if (!checkDistance)
        return true;
    return static_cast<double>(mMingleDistanceSq) > partner->distanceToSqr(BlockPos(mMob));
}

void MingleGoal::searchForPartner(const std::wstring& previousPartner)
{
    if (mSearchTimer % 10 != 0)
        return;
    boost::shared_ptr<POIInstance> poi = getPOI(mPOIType);
    if (poi == NULL)
        return;
    double x = static_cast<double>(poi->mPos.x) + 0.5;
    double y = static_cast<double>(poi->mPos.y) + 0.5;
    double z = static_cast<double>(poi->mPos.z) + 0.5;
    double radius = static_cast<double>(poi->mRadius);
    AABB box(x - radius, y - radius, z - radius, x + radius, y + radius, z + radius);
    std::vector<boost::shared_ptr<Entity> >* entities = mMob->mLevel->getEntitiesOfClass(mPartnerType, &box);
    if (entities == NULL)
        return;
    std::wstring id = mMob->getUUID();
    for (size_t i = 0; i < entities->size(); ++i)
    {
        boost::shared_ptr<Mob> candidate = boost::dynamic_pointer_cast<Mob>(entities->at(i));
        if (candidate == NULL || candidate->getUUID() == id)
            continue;
        if (isPartnerCandidate(candidate, previousPartner) && pairWith(candidate))
            break;
    }
    delete entities;
}

bool MingleGoal::isPartnerCandidate(const boost::shared_ptr<Mob>& candidate, const std::wstring& previousPartner)
{
    MingleComponent* component = candidate->mMingle;
    if (component == NULL || candidate->isBaby())
        return false;
    if (component->mState != MingleComponent::STATE_FIND_PARTNER)
        return false;
    if (component->mPreviousPartnerId == mMob->getUUID())
        return false;
    return candidate->getUUID() != previousPartner;
}

bool MingleGoal::pairWith(const boost::shared_ptr<Mob>& partner)
{
    if (!mMob->getNavigation()->moveTo(partner, mSpeedModifier))
        return false;
    if (partner->mMingle != NULL)
    {
        MingleComponent* partnerComponent = partner->mMingle;
        partnerComponent->mState = MingleComponent::STATE_WAIT_FOR_PARTNER;
        partnerComponent->mPreviousPartnerId = partnerComponent->mPartnerId;
        partnerComponent->mPartnerId = mMob->getUUID();
    }
    MingleComponent* component = getComponent(mMob);
    component->mState = MingleComponent::STATE_APPROACH_PARTNER;
    component->mPreviousPartnerId = component->mPartnerId;
    component->mPartnerId = partner->getUUID();
    return true;
}

void MingleGoal::approachPartner(MingleComponent* component)
{
    boost::shared_ptr<Mob> partner = findPartner(component);
    if (partner == NULL)
        return;
    PathNavigation* navigation = mMob->getNavigation();
    if (static_cast<double>(mMingleDistanceSq) > partner->distanceToSqr(BlockPos(mMob)))
    {
        component->mState = MingleComponent::STATE_MINGLE;
        if (partner->mMingle != NULL)
            partner->mMingle->mState = MingleComponent::STATE_MINGLE;
        navigation->stop();
        return;
    }
    Path* path = navigation->getPath();
    if (path == NULL || path->isDone())
        navigation->moveTo(partner, mSpeedModifier);
}

void MingleGoal::waitForPartner(MingleComponent* component)
{
    mMob->getNavigation()->stop();
    lookAt(findPartner(component));
}

void MingleGoal::mingle(MingleComponent* component)
{
    --mDurationTimer;
    lookAt(findPartner(component));
    if (mDurationTimer % mSoundInterval == 0)
    {
        mMob->playSound(SoundEvents::VILLAGER_YES, 1.0f, 1.0f);
        mSoundInterval = 50 + mMob->mLevel->mRandom->nextInt(50);
    }
}

void MingleGoal::lookAt(const boost::shared_ptr<Mob>& partner)
{
    if (partner != NULL)
        mMob->getLookControl()->setLookAt(partner, 30.0f, 30.0f);
}

void MingleGoal::resetComponent(MingleComponent* component)
{
    component->mState = MingleComponent::STATE_GO_TO_MEETING;
}
