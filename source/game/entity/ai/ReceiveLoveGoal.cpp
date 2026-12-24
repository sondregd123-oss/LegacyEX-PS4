#include "game/entity/ai/ReceiveLoveGoal.hpp"

#include <boost/shared_ptr.hpp>

#include "game/core/EntityType.hpp"
#include "game/entity/ai/LookControl.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/Villager.hpp"

ReceiveLoveGoal::ReceiveLoveGoal(Villager* villager) : Goal(), mVillager(villager)
{
    setRequiredControlFlags(7);
}

bool ReceiveLoveGoal::canUse()
{
    return mVillager->hasLovePartner();
}

bool ReceiveLoveGoal::canContinueToUse()
{
    return mVillager->hasLovePartner();
}

void ReceiveLoveGoal::tick()
{
    boost::shared_ptr<Entity> partner = mVillager->getLovePartnerEntity();
    if (partner == NULL || partner->GetType() != EntityType::VILLAGER)
        return;

    mVillager->getLookControl()->setLookAt(partner, 10.0f, 30.0f);
    if (mVillager->distanceToSqr(partner) > 9.0)
        mVillager->getNavigation()->moveTo(partner, 0.25);
    if (mVillager->getRandom()->nextInt(35) == 0)
        mVillager->mLevel->broadcastEntityEvent(mVillager->shared_from_this(), EntityEvent::LOVE_HEARTS, 0);
}
