#include "game/entity/ai/MakeLoveGoal.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/core/EntityType.hpp"

#include <cfloat>
#include <typeinfo>
#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/entity/ai/LookControl.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/Village.hpp"
#include "game/world/generation/Villages.hpp"
#include "game/world/generation/Villager.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/VillageManager.hpp"
#include "game/core/Path.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/util/Vec3.hpp"

MakeLoveGoal::MakeLoveGoal(Villager* villager)
{
    mVillage = boost::weak_ptr<Village>();
    mPartner = boost::weak_ptr<Villager>();
    mRunningTicks = 0;
    mVillager = villager;
    mLevel = villager->mLevel;
    setRequiredControlFlags(3);
}

bool MakeLoveGoal::villageNeedsMoreVillagers()
{
    boost::shared_ptr<Village> village = mVillage.lock();
    if (village == NULL)
        return false;

    if (!village->isBreedTimerOk())
        return false;

    int maxPopulation = (int)((float)village->getDoorCount() * 0.35);
    return village->getPopulationSize() < maxPopulation;
}

bool MakeLoveGoal::canUse()
{
#ifdef MINECRAFT_PC
    if (Villager::useTradeTiers())
        return canUse114();
#endif
    if (mVillager->getAge() != 0)
        return false;

    if (mVillager->getRandom()->nextInt(500) != 0)
        return false;

    mVillage = mLevel->getVillages()->getClosestVillage(BlockPos(mVillager->shared_from_this()), 0);
    if (!mVillage.lock())
        return false;

    if (!villageNeedsMoreVillagers() || !mVillager->isWillingToBreed(true))
        return false;

    Villager* villager = mVillager;
    boost::shared_ptr<Entity> entity = mLevel->getClosestEntityOfClass(
        typeid(Villager), villager->mBoundingBox->grow(8.0, 3.0, 8.0), villager->shared_from_this());
    if (!entity)
        return false;

    mPartner = boost::weak_ptr<Villager>(boost::dynamic_pointer_cast<Villager>(entity));
    if (mPartner.lock()->getAge() != 0 || !mPartner.lock()->isWillingToBreed(true))
        return false;

    return true;
}

void MakeLoveGoal::start()
{
    mRunningTicks = 300;
#ifdef MINECRAFT_PC
    if (Villager::useTradeTiers())
        return;
#endif
    mVillager->setInLove(true);
}

void MakeLoveGoal::stop()
{
#ifdef MINECRAFT_PC
    if (Villager::useTradeTiers())
    {
        stop114();
        return;
    }
#endif
    mVillage = boost::weak_ptr<Village>();
    mPartner = boost::weak_ptr<Villager>();
    mVillager->setInLove(false);
}

bool MakeLoveGoal::canContinueToUse()
{
#ifdef MINECRAFT_PC
    if (Villager::useTradeTiers())
        return canContinueToUse114();
#endif
    return mPartner.lock() && mRunningTicks > -1 && villageNeedsMoreVillagers() && mVillager->getAge() == 0
           && mVillager->isWillingToBreed(false);
}

void MakeLoveGoal::breed()
{
    mPartner.lock()->setAge(6000);
    mVillager->setAge(6000);

    if (mLevel->canCreateMore(EntityType::VILLAGER, Level::eSpawnType_Breed))
    {
        boost::shared_ptr<Villager> villager = boost::dynamic_pointer_cast<Villager>(
            mVillager->getBreedOffspring(mPartner.lock()));

        mPartner.lock()->setWillingToBreed(false);
        mVillager->setWillingToBreed(false);
        villager->setAge(-24000);
        villager->moveTo(mVillager->mX, mVillager->mY, mVillager->mZ, 0.0f, 0.0f);
        mLevel->addEntity(villager);
        mLevel->broadcastEntityEvent(villager, EntityEvent::LOVE_HEARTS, 0);
    }
}

void MakeLoveGoal::tick()
{
#ifdef MINECRAFT_PC
    if (Villager::useTradeTiers())
    {
        tick114();
        return;
    }
#endif
    --mRunningTicks;

    mVillager->getLookControl()->setLookAt(mPartner.lock(), 10.0F, 30.0F);
    if (mVillager->distanceToSqr(mPartner.lock()) > 2.25)
    {
        mVillager->getNavigation()->moveTo(mPartner.lock(), 0.25);
    }
    else if (mRunningTicks == 0 && mPartner.lock()->isInLove())
    {
        breed();
    }

    if (mVillager->getRandom()->nextInt(35) == 0)
        mLevel->broadcastEntityEvent(mVillager->shared_from_this(), EntityEvent::LOVE_HEARTS, 0);
}

void MakeLoveGoal::setLevel(Level* level)
{
    mLevel = level;
}

#ifdef MINECRAFT_PC

boost::shared_ptr<Villager> MakeLoveGoal::getPartner114()
{
    boost::shared_ptr<Entity> partner = mVillager->getLovePartnerEntity();
    if (partner == NULL || partner->GetType() != EntityType::VILLAGER)
        return boost::shared_ptr<Villager>();
    return boost::static_pointer_cast<Villager>(partner);
}

bool MakeLoveGoal::canUse114()
{
    PathNavigation* navigation = mVillager->getNavigation();
    if (navigation == NULL)
        return false;
    if (mVillager->hasLovePartner() && !mVillager->isLover())
        return false;
    if (mVillager->isBaby())
        return false;
    if (mVillager->getRandom()->nextInt(500) != 0)
        return false;

    DwellerComponent* dweller = mVillager->getDweller();
    if (dweller != NULL)
    {
        boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
        if (village == NULL || !village->canBreed())
            return false;
    }
    if (!mLevel->canCreateMore(EntityType::VILLAGER, Level::eSpawnType_Breed))
        return false;

    std::vector<boost::shared_ptr<Entity> >* villagers =
        mLevel->getEntitiesOfClass(typeid(Villager), mVillager->getBoundingBox()->grow(16.0, 3.0, 16.0));
    BlockPos ownPos(mVillager->mX, mVillager->mY, mVillager->mZ);
    std::wstring ownId = mVillager->getUUID();
    boost::shared_ptr<Villager> chosen;
    double chosenDistance = DBL_MAX;
    if (villagers != NULL)
    {
        for (std::vector<boost::shared_ptr<Entity> >::iterator it = villagers->begin(); it != villagers->end(); ++it)
        {
            boost::shared_ptr<Villager> candidate = boost::static_pointer_cast<Villager>(*it);
            if (candidate.get() == mVillager || !candidate->isAlive())
                continue;
            if (!candidate->getLovePartner().empty())
            {
                if (candidate->getLovePartner() == ownId)
                {
                    chosen = candidate;
                    break;
                }
                continue;
            }
            double distance = ownPos.distSqr(candidate->mX, candidate->mY, candidate->mZ);
            if (distance > chosenDistance || candidate->isBaby() || !candidate->isWillingToBreed(true))
                continue;
            if (!navigation->moveTo(candidate, 0.6000000238418579))
                continue;
            chosen = candidate;
            chosenDistance = distance;
        }
        delete villagers;
    }
    if (chosen == NULL)
        return false;

    mVillager->setLovePartner(chosen->getUUID());
    mVillager->setLover(true);
    chosen->setLovePartner(ownId);
    chosen->setLover(false);
    chosen->stopAllGoals();
    return true;
}

bool MakeLoveGoal::canContinueToUse114()
{
    if (mRunningTicks < 0 || mVillager->isBaby() || !mVillager->hasLovePartner())
        return false;
    DwellerComponent* dweller = mVillager->getDweller();
    if (dweller != NULL)
    {
        boost::shared_ptr<VillageDwelling> village = dweller->getVillage();
        if (village == NULL || !village->canBreed())
            return false;
    }

    boost::shared_ptr<Villager> partner = getPartner114();
    if (partner == NULL || !partner->isWillingToBreed(true))
        return false;
    if (mVillager->distanceToSqr(partner) <= 2.25)
        return true;
    PathNavigation* navigation = mVillager->getNavigation();
    if (isPartnerWaiting(partner))
        return true;
    return navigation->moveTo(partner, 0.6000000238418579) && isPartnerWaiting(partner);
}

bool MakeLoveGoal::isPartnerWaiting(const boost::shared_ptr<Villager>& partner)
{
    Path* path = mVillager->getNavigation()->getPath();
    return path != NULL && path->endsInXZ(Vec3::newTemp(partner->mXo, partner->mYo, partner->mZo));
}

void MakeLoveGoal::stop114()
{
    boost::shared_ptr<Entity> partner = mVillager->getLovePartnerEntity();
    if (partner != NULL)
    {
        Villager* villager = dynamic_cast<Villager*>(partner.get());
        if (villager != NULL)
            villager->setLovePartner(L"");
    }
    mVillager->setLovePartner(L"");
}

void MakeLoveGoal::tick114()
{
    --mRunningTicks;
    boost::shared_ptr<Villager> partner = getPartner114();
    if (partner == NULL)
        return;

    mVillager->getLookControl()->setLookAt(partner, 10.0f, 30.0f);
    if (mRunningTicks == 0 && partner->hasLovePartner() && mVillager->distanceToSqr(partner) <= 2.25)
        breed114(partner);
    if (mVillager->getRandom()->nextInt(35) == 0)
        mLevel->broadcastEntityEvent(mVillager->shared_from_this(), EntityEvent::LOVE_HEARTS, 0);
}

void MakeLoveGoal::breed114(const boost::shared_ptr<Villager>& partner)
{
    boost::shared_ptr<Villager> child(new Villager(mLevel));
    child->moveTo(mVillager->mX, mVillager->mY, mVillager->mZ, mVillager->mYRot, mVillager->mXRot);
    child->finalizeBabySpawn(mLevel->getCurrentDifficultyAt(BlockPos(mVillager->mX, mVillager->mY, mVillager->mZ)));
    child->setPersistenceRequired(true);
    mLevel->addEntity(child);

    if (!mVillager->isWillingToBreed(false))
        mVillager->eatFoodToBreed();
    mVillager->setWillingToBreed(false);
    if (!partner->isWillingToBreed(false))
        partner->eatFoodToBreed();
    partner->setWillingToBreed(false);
}
#endif
