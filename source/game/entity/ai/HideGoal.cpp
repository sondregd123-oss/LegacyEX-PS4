#include "game/entity/ai/HideGoal.hpp"

#include <climits>

#include "game/core/Path.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/RaidComponent.hpp"
#include "game/world/generation/VillageManager.hpp"

HideGoal::HideGoal(Mob* mob, double speedModifier, float duration)
    : MoveToPOIGoal(mob, speedModifier, POIInstance::TYPE_BED, 0.0f),
      mRetries(0)
{
    mMaxStayTicks = static_cast<int>(duration * 20.0f);
    mRejectPartialPaths = false;
    setStartTickBase(40);
    setRequiredControlFlags(1);
}

bool HideGoal::canUse()
{
    RaidComponent* raid = mMob->getRaidComponent();
    if (raid == NULL)
        return false;
    if (raid->mReactToBell)
    {
#ifdef MINECRAFT_PC
        DwellerComponent* dweller = mMob->getDweller();
        if (!raid->mIsInRaid && dweller != NULL)
        {
            boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
            if (village != NULL)
                village->soundTheAlarm();
        }
#endif
        return MoveToPOIGoal::canUse();
    }

    DwellerComponent* dweller = mMob->getDweller();
    if (dweller == NULL)
        return false;
    boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
    if (village == NULL)
        return false;
    if (village->getRaid() == NULL)
    {
        raid->mIsInRaid = false;
        raid->mReactToBell = false;
        return false;
    }
    mMaxStayTicks = INT_MAX;
    raid->mIsInRaid = true;
    return MoveToPOIGoal::canUse();
}

bool HideGoal::canContinueToUse()
{
    RaidComponent* raid = mMob->getRaidComponent();
    DwellerComponent* dweller = mMob->getDweller();
    if (raid != NULL && raid->mIsInRaid && dweller != NULL)
    {
        boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
        if (village != NULL && village->getRaid() == NULL)
            return false;
    }
    return BaseMoveToGoal::canContinueToUse();
}

void HideGoal::stop()
{
    RaidComponent* raid = mMob->getRaidComponent();
    if (raid != NULL)
    {
        if (raid->mIsInRaid || (raid->mReactToBell && mStayTicks > mMaxStayTicks) || mRetries >= 4)
        {
            raid->mIsInRaid = false;
            raid->mReactToBell = false;
            mRetries = 0;
        }
        else if (raid->mReactToBell)
        {
            ++mRetries;
        }
    }
    BaseMoveToGoal::stop();
    mUseAABB = false;
    mStayTicks = 0;
}

boost::shared_ptr<POIInstance> HideGoal::getPOI(int poiType)
{
    boost::shared_ptr<POIInstance> poi = MoveToPOIGoal::getPOI(poiType);
    if (poi == NULL)
        return poi;
    if (mRetries <= 1 && mMob->getNavigation()->getPath() != NULL)
        return poi;
    DwellerComponent* dweller = mMob->getDweller();
    boost::shared_ptr<VillageDwelling> village = dweller != NULL ? dweller->getVillage() : boost::shared_ptr<VillageDwelling>();
    if (village == NULL)
        return poi;
    return village->getClosestClaimedPOI(poiType, BlockPos(mMob->mXo, mMob->mYo, mMob->mZo));
}
