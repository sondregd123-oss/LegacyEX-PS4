#include "game/world/generation/DwellerComponent.hpp"

#include "game/core/DamageSource.hpp"
#include "game/core/EntityType.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/VillageManager.hpp"
#include "game/world/generation/Villager.hpp"

static const int JOIN_RADIUS = 64;

DwellerComponent::DwellerComponent(Mob* mob, int role, long long updateBase, int updateVariance, bool canFindPOI,
                                   bool canMigrate, int firstFoundingReward, float migrationRadius)
    : mMob(mob),
      mDwellingType(0),
      mRole(role),
      mUpdateBase(updateBase),
      mUpdateVariance(updateVariance),
      mFirstFoundingReward(firstFoundingReward),
      mMigrationRadius(migrationRadius),
      mCanFindPOI(canFindPOI),
      mCanMigrate(canMigrate),
      mHasJoined(false),
      mRewardPlayersOnFirstFounding(true),
      mCountdown(0),
      mHandledHurtTimestamp(-1)
{
}

VillageManager* DwellerComponent::getManager()
{
    ServerLevel* level = dynamic_cast<ServerLevel*>(mMob->mLevel);
    if (level == NULL)
        return NULL;
    return level->getVillageManager();
}

void DwellerComponent::tick()
{
    VillageManager* manager = getManager();
    if (manager == NULL)
        return;

    if (mMob->isAlive() && mMob->getLastHurtByMobTimestamp() != mHandledHurtTimestamp)
    {
        boost::shared_ptr<LivingEntity> attacker = mMob->getLastHurtByMob();
        if (attacker != NULL)
        {
            mHandledHurtTimestamp = mMob->getLastHurtByMobTimestamp();
            onLastHurtBy(attacker);
        }
    }

    if (mCountdown == 0)
    {
        BlockPos pos(mMob->mX, mMob->mY, mMob->mZ);
        if (mCanFindPOI)
            manager->queueScan(pos);
        mCountdown = mUpdateBase + mMob->mLevel->mRandom->nextInt(mUpdateVariance);

        boost::shared_ptr<VillageDwelling> village = manager->getVillageByUuid(mDwellingUniqueId);
        if (!needsNewVillage(village.get()))
        {
            if (village != NULL)
                village->refreshDweller(mRole, mMob->getUUID());
        }
        else
        {
            joinVillage(manager->getClosestVillage(pos, JOIN_RADIUS));
        }
    }
    if (mCountdown != 0)
        --mCountdown;
}

bool DwellerComponent::needsNewVillage(VillageDwelling* village)
{
    if (!mCanMigrate && mHasJoined)
        return false;
    if (village == NULL)
        return true;
    if (mVillage.lock().get() != village)
        return true;
    const AABB& bounds = village->mBounds;
    double grow = static_cast<double>(mMigrationRadius);
    bool inside = mMob->mX > bounds.mMinX - grow && mMob->mX < bounds.mMaxX + grow && mMob->mY > bounds.mMinY - grow
                  && mMob->mY < bounds.mMaxY + grow && mMob->mZ > bounds.mMinZ - grow && mMob->mZ < bounds.mMaxZ + grow;
    return !inside;
}

void DwellerComponent::onLastHurtBy(const boost::shared_ptr<LivingEntity>& attacker)
{
    boost::shared_ptr<VillageDwelling> village = mVillage.lock();
    if (village == NULL || attacker == NULL)
        return;
    if (mRole == VillageDwelling::ROLE_DEFENDER)
    {
        village->addAggressor(attacker->getUUID());
        return;
    }
    if (mRole != VillageDwelling::ROLE_INHABITANT)
        return;
    village->addAggressor(attacker->getUUID());
    if (!eTYPE_DERIVED_FROM(EntityType::PLAYER, attacker->GetType()))
        return;
    village->modifyStanding(attacker->getUUID(), mMob->isBaby() ? -3 : -1);
    if (mMob->isAlive())
        mMob->mLevel->broadcastEntityEvent(mMob->shared_from_this(), EntityEvent::VILLAGER_ANGRY, 0);
}

void DwellerComponent::joinVillage(const boost::shared_ptr<VillageDwelling>& village)
{
    boost::shared_ptr<VillageDwelling> oldVillage = mVillage.lock();
    if (village == NULL || village == oldVillage)
        return;
    std::wstring id = mMob->getUUID();
    if (oldVillage != NULL)
        oldVillage->removeDweller(mRole, id);
    village->addDweller(mRole, id);
    mVillage = village;
    mDwellingUniqueId = village->mUuid;
    mHasJoined = true;
    if (mRole == VillageDwelling::ROLE_INHABITANT && mRewardPlayersOnFirstFounding)
    {
        mRewardPlayersOnFirstFounding = false;
        village->rewardAllPlayers(mFirstFoundingReward);
    }
}

void DwellerComponent::setVillageById(const std::wstring& villageId)
{
    if (villageId == mDwellingUniqueId)
        return;
    std::wstring id = mMob->getUUID();
    boost::shared_ptr<VillageDwelling> oldVillage = mVillage.lock();
    if (oldVillage != NULL)
        oldVillage->removeDweller(mRole, id);
    boost::shared_ptr<VillageDwelling> village;
    VillageManager* manager = getManager();
    if (manager != NULL)
        village = manager->getVillageByUuid(villageId);
    mVillage = village;
    if (village == NULL)
    {
        mDwellingUniqueId = L"";
        return;
    }
    village->addDweller(mRole, id);
    mDwellingUniqueId = villageId;
}

void DwellerComponent::onDeath(const DamageSource* source)
{
    boost::shared_ptr<VillageDwelling> village = mVillage.lock();
    if (village == NULL)
        return;
    if (mRole == VillageDwelling::ROLE_INHABITANT)
    {
        boost::shared_ptr<Entity> killer = source->getEntity();
        if (killer == NULL)
        {
            if (mMob->mLevel->getNearestPlayer(mMob->shared_from_this(), 16.0, -1.0) != NULL)
                village->setBreedCooldown();
        }
        else if (eTYPE_DERIVED_FROM(EntityType::PLAYER, killer->GetType()))
        {
            village->modifyStanding(killer->getName(), -2);
        }
        else if (eTYPE_DERIVED_FROM(EntityType::MONSTER, killer->GetType()))
        {
            village->setBreedCooldown();
        }
    }
    village->removeDweller(mRole, mMob->getUUID());
}

boost::shared_ptr<VillageDwelling> DwellerComponent::getVillage()
{
    return mVillage.lock();
}

int DwellerComponent::getRole()
{
    return mRole;
}

bool DwellerComponent::keepsJob()
{
    if (mMob->isBaby())
        return false;
    Villager* villager = dynamic_cast<Villager*>(mMob);
    if (villager == NULL || villager->getTradeExperience() <= 0)
        return false;
    return !mPreferredProfession.empty();
}

const std::wstring& DwellerComponent::getPreferredProfession()
{
    return mPreferredProfession;
}

void DwellerComponent::setPreferredProfession(const std::wstring& profession)
{
    if (mMob->isBaby())
        return;
    Villager* villager = dynamic_cast<Villager*>(mMob);
    if (villager != NULL && villager->getTradeExperience() > 0)
        return;
    mPreferredProfession = profession;
}

void DwellerComponent::clearPreferredProfession()
{
    mPreferredProfession = L"";
}

void DwellerComponent::load(CompoundTag* tag)
{
    mDwellingUniqueId = tag->getString(L"DwellingUniqueID");
    mRewardPlayersOnFirstFounding = tag->getBoolean(L"RewardPlayersOnFirstFounding");
    mPreferredProfession = tag->getString(L"PreferredProfession");
}

void DwellerComponent::save(CompoundTag* tag)
{
    tag->putString(L"DwellingUniqueID", mDwellingUniqueId);
    tag->putBoolean(L"RewardPlayersOnFirstFounding", mRewardPlayersOnFirstFounding);
    tag->putInt(L"DwellingType", mDwellingType);
    tag->putInt(L"DwellerRole", mRole);
    tag->putString(L"PreferredProfession", mPreferredProfession);
}
