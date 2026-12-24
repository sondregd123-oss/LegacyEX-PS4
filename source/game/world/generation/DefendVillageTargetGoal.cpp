#include "game/world/generation/DefendVillageTargetGoal.hpp"

#include <boost/shared_ptr.hpp>

#include "game/entity/mob/Entity.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/util/Random.hpp"
#include "game/world/generation/Village.hpp"
#include "game/world/generation/VillagerGolem.hpp"
#ifdef MINECRAFT_PC
#include "game/world/generation/Player.hpp"
#include "game/world/generation/VillageManager.hpp"
#include "platform/pc/PcUpdate114.hpp"
#endif

DefendVillageTargetGoal::DefendVillageTargetGoal(VillagerGolem* golem) : TargetGoal(golem, false, true)
{
    mGolem = golem;
    setRequiredControlFlags(1);
}

bool DefendVillageTargetGoal::canUse()
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        return canUse114();
#endif
    boost::shared_ptr<Village> village = mGolem->getVillage();
    if (village == NULL)
    {
        return false;
    }

    mVillageAggressorTarget = boost::weak_ptr<LivingEntity>(
        village->getClosestAggressor(boost::dynamic_pointer_cast<LivingEntity>(mGolem->shared_from_this())));

    boost::shared_ptr<LivingEntity> target = mVillageAggressorTarget.lock();
    if (target != NULL && eTYPE_DERIVED_FROM(EntityType::CREEPER, target->GetType()))
    {
        return false;
    }
    else if (canAttack(target, false))
    {
        return true;
    }
    else if (mMob->getRandom()->nextInt(20) == 0)
    {
        mVillageAggressorTarget = village->getClosestBadStandingPlayer(
            boost::dynamic_pointer_cast<LivingEntity>(mGolem->shared_from_this()));
        return canAttack(mVillageAggressorTarget.lock(), false);
    }
    else
    {
        return false;
    }
}

void DefendVillageTargetGoal::start()
{
    mGolem->setTarget(mVillageAggressorTarget.lock());
    TargetGoal::start();
}

#ifdef MINECRAFT_PC
bool DefendVillageTargetGoal::canUse114()
{
    boost::shared_ptr<VillageDwelling> village = mGolem->getDwellingVillage();
    if (village == NULL)
        return false;

    mVillageAggressorTarget = village->getClosestAggressor(mGolem);
    boost::shared_ptr<LivingEntity> target = mVillageAggressorTarget.lock();
    if (target != NULL && eTYPE_DERIVED_FROM(EntityType::CREEPER, target->GetType()))
        return false;
    if (canAttack(target, false))
        return true;
    if (mMob->getRandom()->nextInt(20) != 0)
        return false;
    mVillageAggressorTarget = village->getClosestBadStandingPlayer(mGolem);
    return canAttack(mVillageAggressorTarget.lock(), false);
}
#endif
