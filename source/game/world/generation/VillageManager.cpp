#include "game/world/generation/VillageManager.hpp"

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>

#include "game/client/audio/SoundEvent.hpp"
#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/core/Difficulty.hpp"
#include "game/core/Direction.hpp"
#include "game/core/GenericStats.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/Mth.hpp"
#include "game/core/StringIds.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/data/Tag.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/MobEffectInstance.hpp"
#include "game/entity/mob/MobEffects.hpp"
#include "game/item/SpawnEggItem.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/server/WanderingTraderSpawner.hpp"
#include "game/util/Random.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/block/BedBlock.hpp"
#include "game/world/block/BellBlockEntity.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/DimensionType.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/Raid.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/Villager.hpp"

static const size_t SCAN_QUEUE_LIMIT = 65;
static const size_t UNCLAIMED_LIMIT = 32;
static const long long DWELLER_TIMEOUT = 24000;
static const int POI_VILLAGE_RADIUS = 64;
static const long long AGGRESSOR_MEMORY = 300;
static const int STANDING_MIN = -30;
static const int STANDING_MAX = 10;
static const int BAD_STANDING = -15;
static const double RAID_AREA_GROWTH = 32.0;
static const long long RAID_TIMEOUT = 48000;

static double centreX(const AABB& box)
{
    return (box.mMinX + box.mMaxX) * 0.5;
}

static double centreY(const AABB& box)
{
    return (box.mMinY + box.mMaxY) * 0.5;
}

static double centreZ(const AABB& box)
{
    return (box.mMinZ + box.mMaxZ) * 0.5;
}

static bool containsGrown(const AABB& box, double grow, double x, double y, double z)
{
    return x > box.mMinX - grow && x < box.mMaxX + grow && y > box.mMinY - grow && y < box.mMaxY + grow
           && z > box.mMinZ - grow && z < box.mMaxZ + grow;
}

POIInstance::POIInstance(const BlockPos& pos, bool useAABB, const std::wstring& name, int type, float radius,
                         long long capacity, long long weight, SoundEvent* soundEvent, const std::wstring& initEvent,
                         const std::wstring& endEvent)
    : mPos(pos),
      mName(name),
      mInitEvent(initEvent),
      mEndEvent(endEvent),
      mSoundEvent(soundEvent),
      mType(type),
      mRadius(radius),
      mOwnerCount(0),
      mCapacity(capacity),
      mWeight(weight),
      mSkipCount(0),
      mUseAABB(useAABB),
      mVillage(NULL)
{
}

void POIInstance::addOwner(long long count)
{
    if (mCapacity != 0)
        mOwnerCount += count;
}

void POIInstance::removeOwner(long long count)
{
    if (mCapacity != 0)
        mOwnerCount -= count;
}

bool POIInstance::isFull()
{
    return mOwnerCount == mCapacity;
}

bool POIInstance::isReachable()
{
    return mSkipCount < 3;
}

void POIInstance::spawnParticles(ServerLevel* level, const ParticleType* particle)
{
    if (mSkipCount > 2)
        return;
    const BlockState* state = level->getBlockState(mPos);
    const AABB* shape = state->getBlock()->getShape(state, level, mPos);
    double xSize = shape->mMaxX - shape->mMinX;
    double ySize = shape->mMaxY - shape->mMinY;
    double zSize = shape->mMaxZ - shape->mMinZ;
    for (int i = 0; i < 5; ++i)
    {
        double x = static_cast<double>(mPos.x) + static_cast<double>(level->mRandom->nextFloat()) * xSize + 0.2;
        double y = static_cast<double>(mPos.y) + static_cast<double>(level->mRandom->nextFloat()) * ySize + 1.0;
        double z = static_cast<double>(mPos.z) + static_cast<double>(level->mRandom->nextFloat()) * zSize + 0.2;
        double xSpeed = level->mRandom->nextGaussian() * 0.02;
        double ySpeed = level->mRandom->nextGaussian() * 0.02;
        double zSpeed = level->mRandom->nextGaussian() * 0.02;
        level->sendParticles(particle, true, x, y, z, 0, xSpeed, ySpeed, zSpeed, 1.0, arrayWithLength<int>());
    }
}

VillageDwelling::VillageDwelling(VillageManager* manager, const std::wstring& uuid)
    : mUuid(uuid),
      mBounds(0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
      mManager(manager),
      mRaidBounds(0.0, 0.0, 0.0, 0.0, 0.0, 0.0),
      mTick(0),
      mMTick(0),
      mVHTime(0),
      mInitialized(false),
      mVersion(0),
      mRaid(NULL),
      mNextRaidBellTick(0)
{
}

VillageDwelling::~VillageDwelling()
{
    delete mRaid;
}

void VillageDwelling::tick(long long tick)
{
    if (mTick == tick)
        return;
    mTick = tick;
    updateAggressors();
    updateDwellerTimes();
    validatePOIs();
    if (mTick % 30 == 0)
        assignPOIs();
    if (mManager->getLevel()->getGameRules()->getBoolean(GameRules::RULE_DOMOBSPAWNING))
    {
        int beds = countBeds();
        trySpawnGolem(beds);
        trySpawnCat(beds);
    }
    tickRaid();
    if (mVHTime != 0 && mManager->getLevel()->getGameTime() < mVHTime)
        applyHeroOfTheVillage();
}

void VillageDwelling::updateAggressors()
{
    ServerLevel* level = mManager->getLevel();
    size_t i = 0;
    while (i < mAggressors.size())
    {
        boost::shared_ptr<Entity> entity = level->getEntityByUUID(mAggressors[i].mId);
        if (entity != NULL && entity->isAlive() && mAggressors[i].mTime + AGGRESSOR_MEMORY >= mTick)
            ++i;
        else
            mAggressors.erase(mAggressors.begin() + i);
    }
}

void VillageDwelling::addAggressor(const std::wstring& id)
{
    for (size_t i = 0; i < mAggressors.size(); ++i)
    {
        if (mAggressors[i].mId == id)
        {
            mAggressors[i].mTime = mTick;
            return;
        }
    }
    AggressorEntry entry;
    entry.mId = id;
    entry.mTime = mTick;
    mAggressors.push_back(entry);
}

void VillageDwelling::findClosest(Mob* mob, const std::vector<std::wstring>& ids,
                                  boost::shared_ptr<LivingEntity>& closest, float& closestDistance)
{
    ServerLevel* level = mManager->getLevel();
    for (size_t i = 0; i < ids.size(); ++i)
    {
        boost::shared_ptr<LivingEntity> entity =
            boost::dynamic_pointer_cast<LivingEntity>(level->getEntityByUUID(ids[i]));
        if (entity == NULL)
            continue;
        float distance = static_cast<float>(entity->distanceToSqr(mob->shared_from_this()));
        if (closestDistance > distance)
        {
            closest = entity;
            closestDistance = distance;
        }
    }
}

boost::shared_ptr<LivingEntity> VillageDwelling::getClosestAggressor(Mob* mob)
{
    boost::shared_ptr<LivingEntity> closest;
    float closestDistance = FLT_MAX;
    std::vector<std::wstring> ids;
    for (size_t i = 0; i < mAggressors.size(); ++i)
        ids.push_back(mAggressors[i].mId);
    findClosest(mob, ids, closest, closestDistance);
    ids.clear();
    for (size_t i = 0; i < mDwellers[ROLE_HOSTILE].size(); ++i)
        ids.push_back(mDwellers[ROLE_HOSTILE][i].mId);
    findClosest(mob, ids, closest, closestDistance);
    return closest;
}

int VillageDwelling::modifyStanding(const std::wstring& playerId, int amount)
{
    for (size_t i = 0; i < mPlayerStanding.size(); ++i)
    {
        if (mPlayerStanding[i].first == playerId)
        {
            mPlayerStanding[i].second = Mth::clamp(mPlayerStanding[i].second + amount, STANDING_MIN, STANDING_MAX);
            return mPlayerStanding[i].second;
        }
    }
    int standing = Mth::clamp(amount, STANDING_MIN, STANDING_MAX);
    mPlayerStanding.push_back(std::make_pair(playerId, standing));
    return standing;
}

void VillageDwelling::rewardAllPlayers(int amount)
{
    for (size_t i = 0; i < mPlayerStanding.size(); ++i)
        mPlayerStanding[i].second = Mth::clamp(mPlayerStanding[i].second + amount, STANDING_MIN, STANDING_MAX);
}

boost::shared_ptr<Player> VillageDwelling::getClosestBadStandingPlayer(Mob* mob)
{
    ServerLevel* level = mManager->getLevel();
    boost::shared_ptr<Player> closest;
    float closestDistance = FLT_MAX;
    for (size_t i = 0; i < mPlayerStanding.size(); ++i)
    {
        if (mPlayerStanding[i].second > BAD_STANDING)
            continue;
        boost::shared_ptr<Player> player = level->getPlayerByUUID(mPlayerStanding[i].first);
        if (player == NULL)
            continue;
        float distance = static_cast<float>(player->distanceToSqr(mob->shared_from_this()));
        if (distance > closestDistance)
            continue;
        closest = player;
        closestDistance = distance;
    }
    return closest;
}

void VillageDwelling::trySpawnGolem(int beds)
{
    size_t golemsWanted = mDwellers[ROLE_INHABITANT].size() / 10;
    if (beds <= 20 || mDwellers[ROLE_DEFENDER].size() >= golemsWanted)
        return;
    if (mManager->getLevel()->mRandom->nextInt(7000) != 0)
        return;
    BlockPos center(Mth::floor(centreX(mBounds)), Mth::floor(centreY(mBounds)), Mth::floor(centreZ(mBounds)));
    BlockPos pos;
    if (!findSpawnPos(center, BlockPos(2, 4, 2), pos))
        return;
    boost::shared_ptr<Mob> golem = spawnVillageMob(L"villager_golem", pos, L"");
    if (golem == NULL)
        return;
    golem->fireEvent(L"minecraft:from_village");
    addDweller(ROLE_DEFENDER, golem->getUUID());
}

void VillageDwelling::trySpawnCat(int beds)
{
    ServerLevel* level = mManager->getLevel();
    size_t cats = mDwellers[ROLE_PASSIVE].size();
    if (cats >= static_cast<size_t>(beds / 4) || cats > 9)
        return;
    if (level->mRandom->nextInt(200) != 0)
        return;
    BlockPos center(Mth::floor(centreX(mBounds)), Mth::floor(centreY(mBounds)), Mth::floor(centreZ(mBounds)));
    BlockPos pos;
    if (!findSpawnPos(center, BlockPos(1, 1, 1), pos))
        return;
    std::wstring event = L"";
    float moon = level->getMoonBrightness();
    if (moon >= 0.8f && moon <= 1.0f && level->mRandom->nextInt(2) == 0)
        event = L"spawn_midnight_cat";
    boost::shared_ptr<Mob> cat = spawnVillageMob(L"cat", pos, event);
    if (cat != NULL)
        addDweller(ROLE_PASSIVE, cat->getUUID());
}

bool VillageDwelling::findSpawnPos(const BlockPos& center, const BlockPos& size, BlockPos& found)
{
    Random* random = mManager->getLevel()->mRandom;
    for (int attempt = 0; attempt < 10; ++attempt)
    {
        int z = random->nextInt(16) - 8;
        int y = random->nextInt(6) - 3;
        int x = random->nextInt(16) - 8;
        BlockPos pos = center.offset(x, y, z);
        if (containsGrown(mBounds, 0.0, pos.x, pos.y, pos.z) && isAreaClear(pos, size))
        {
            found = pos;
            return true;
        }
    }
    return false;
}

bool VillageDwelling::isAreaClear(const BlockPos& pos, const BlockPos& size)
{
    ServerLevel* level = mManager->getLevel();
    const BlockState* below = level->getBlockState(pos.below());
    if (!below->isTopSolidBlocking() && below->getBlock() != Blocks::grass_path)
        return false;
    int x0 = pos.x - size.x / 2;
    int z0 = pos.z - size.z / 2;
    for (int x = x0; x < x0 + size.x; ++x)
    {
        for (int y = pos.y; y < pos.y + size.y; ++y)
        {
            for (int z = z0; z < z0 + size.z; ++z)
            {
                const BlockState* state = level->getBlockState(BlockPos(x, y, z));
                if (state->isSolidBlockingCubeAndNotSignalSource() || state->getBlock() == Blocks::grass_path)
                    return false;
            }
        }
    }
    return true;
}

boost::shared_ptr<Mob> VillageDwelling::spawnVillageMob(const wchar_t* type, const BlockPos& pos,
                                                        const std::wstring& event)
{
    int error = 0;
    bool added = false;
    boost::shared_ptr<Entity> entity = SpawnEggItem::spawnMobAt(mManager->getLevel(), ResourceLocation(type), pos.x,
                                                                pos.y, pos.z, &error, event, &added);
    if (!added)
        return boost::shared_ptr<Mob>();
    return boost::dynamic_pointer_cast<Mob>(entity);
}

void VillageDwelling::updateDwellerTimes()
{
    for (int role = 0; role < ROLE_COUNT; ++role)
    {
        size_t i = 0;
        while (i < mDwellers[role].size())
        {
            if (mDwellers[role][i].mTicksUnseen > DWELLER_TIMEOUT)
            {
                std::wstring id = mDwellers[role][i].mId;
                removeDweller(role, id);
                continue;
            }
            ++mDwellers[role][i].mTicksUnseen;
            ++i;
        }
    }
}

void VillageDwelling::validatePOIs()
{
    ServerLevel* level = mManager->getLevel();
    bool removed = false;
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[type].lock();
            if (poi == NULL || !level->hasChunkAt(poi->mPos))
                continue;
            if (mManager->isPOIBlock(level->getBlockState(poi->mPos)) && poi->isReachable())
                continue;

            boost::shared_ptr<Mob> mob = getMob(mClaims[i].mId);
            if (mob != NULL && mob->getDweller() != NULL)
            {
                DwellerComponent* dweller = mob->getDweller();
                if (!dweller->keepsJob())
                {
                    dweller->clearPreferredProfession();
                    mob->fireEvent(poi->mEndEvent);
                }
                spawnMobParticles(mob, PARTICLE_ANGRY_VILLAGER);
                level->playSound(boost::shared_ptr<Player>(), BlockPos(mob), SoundEvents::VILLAGER_NO,
                                 SoundSource::eSoundSource_Neutral, 1.0f, 1.0f, 16.0f);
            }
            removePOI(poi);
            removed = true;
        }
    }
    if (removed)
        recalcBounds();
}

void VillageDwelling::assignPOIs()
{
    bool hadUnclaimed[POIInstance::TYPE_COUNT];
    for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        hadUnclaimed[type] = !mUnclaimed[type].empty();

    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            if (!hadUnclaimed[type] || mClaims[i].mPOIs[type].lock() != NULL)
                continue;
            std::wstring id = mClaims[i].mId;
            if (tryClaimPOI(type, id))
                break;
        }
    }

    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        boost::shared_ptr<POIInstance> job = mClaims[i].mPOIs[POIInstance::TYPE_JOB_SITE].lock();
        if (job == NULL || job->mInitEvent.empty())
            continue;
        boost::shared_ptr<Villager> villager = boost::dynamic_pointer_cast<Villager>(getMob(mClaims[i].mId));
        if (villager == NULL || villager->isBaby() || villager->getDweller() == NULL
            || villager->getTradeExperience() > 0 || job->mName == villager->getVillagerProfessionName())
            continue;
        villager->fireEvent(job->mInitEvent);
        villager->getDweller()->setPreferredProfession(job->mName);
    }
}

bool VillageDwelling::tryClaimPOI(int type, const std::wstring& id)
{
    std::vector<boost::weak_ptr<POIInstance> >& unclaimed = mUnclaimed[type];
    if (unclaimed.empty())
        return true;

    if (type != POIInstance::TYPE_JOB_SITE)
    {
        while (!unclaimed.empty())
        {
            boost::shared_ptr<POIInstance> poi = unclaimed.front().lock();
            if (poi == NULL || poi->isFull())
            {
                unclaimed.erase(unclaimed.begin());
                continue;
            }
            claimPOI(id, poi);
            if (poi->isFull())
                unclaimed.erase(unclaimed.begin());
            return true;
        }
        return true;
    }

    boost::shared_ptr<Mob> mob = getMob(id);
    if (mob == NULL || mob->isBaby() || mob->getDweller() == NULL
        || mob->getDweller()->getRole() != ROLE_INHABITANT)
        return false;
    boost::shared_ptr<Villager> villager = boost::dynamic_pointer_cast<Villager>(mob);
    if (villager != NULL && villager->getVillagerProfession() == Villager::PROFESSION_NITWIT)
        return true;

    DwellerComponent* dweller = mob->getDweller();
    if (dweller->keepsJob())
        claimPreferredJobSite(id, dweller->getPreferredProfession());
    else
        claimWeightedJobSite(id);
    return true;
}

bool VillageDwelling::claimPreferredJobSite(const std::wstring& id, const std::wstring& profession)
{
    std::vector<boost::weak_ptr<POIInstance> >& unclaimed = mUnclaimed[POIInstance::TYPE_JOB_SITE];
    size_t i = 0;
    while (i < unclaimed.size())
    {
        boost::shared_ptr<POIInstance> poi = unclaimed[i].lock();
        if (poi == NULL || poi->isFull())
        {
            unclaimed.erase(unclaimed.begin() + i);
            continue;
        }
        if (poi->mName == profession)
        {
            claimPOI(id, poi);
            if (poi->isFull())
                unclaimed.erase(unclaimed.begin() + i);
            return true;
        }
        ++i;
    }
    return false;
}

bool VillageDwelling::claimWeightedJobSite(const std::wstring& id)
{
    std::vector<boost::weak_ptr<POIInstance> >& unclaimed = mUnclaimed[POIInstance::TYPE_JOB_SITE];
    std::vector<boost::shared_ptr<POIInstance> > candidates;
    size_t i = 0;
    while (i < unclaimed.size())
    {
        boost::shared_ptr<POIInstance> poi = unclaimed[i].lock();
        if (poi == NULL || poi->isFull())
        {
            unclaimed.erase(unclaimed.begin() + i);
            continue;
        }
        candidates.push_back(poi);
        ++i;
    }

    long long totalWeight = 0;
    for (i = 0; i < candidates.size(); ++i)
        totalWeight += candidates[i]->mWeight;
    int roll = mManager->getLevel()->mRandom->nextInt(static_cast<int>(totalWeight));
    for (i = 0; i < candidates.size(); ++i)
    {
        roll -= static_cast<int>(candidates[i]->mWeight);
        if (roll < 0)
        {
            claimPOI(id, candidates[i]);
            if (candidates[i]->isFull())
                unclaimed.erase(unclaimed.begin() + i);
            return true;
        }
    }
    return false;
}

void VillageDwelling::claimPOI(const std::wstring& id, const boost::shared_ptr<POIInstance>& poi)
{
    boost::shared_ptr<Mob> mob = getMob(id);
    if (mob == NULL)
        return;
    ServerLevel* level = mManager->getLevel();

    poi->mVillage = this;
    ClaimEntry* claims = getClaims(id);
    if (claims == NULL)
    {
        ClaimEntry entry;
        entry.mId = id;
        mClaims.push_back(entry);
        claims = &mClaims.back();
    }
    claims->mPOIs[poi->mType] = poi;

    mob->fireEvent(poi->mInitEvent);
    if (poi->mType == POIInstance::TYPE_JOB_SITE && mob->getDweller() != NULL)
        mob->getDweller()->setPreferredProfession(poi->mName);
    spawnMobParticles(mob, PARTICLE_HAPPY_VILLAGER);
    poi->spawnParticles(level, PARTICLE_HAPPY_VILLAGER);
    level->playSound(boost::shared_ptr<Player>(), BlockPos(mob), SoundEvents::VILLAGER_YES,
                     SoundSource::eSoundSource_Neutral, 1.0f, 1.0f, 16.0f);
    poi->addOwner(1);
}

void VillageDwelling::addDweller(int role, const std::wstring& id)
{
    if (role < 0 || role >= ROLE_COUNT)
        return;
    if (!hasDweller(role, id))
    {
        DwellerEntry entry;
        entry.mId = id;
        entry.mTicksUnseen = 0;
        mDwellers[role].push_back(entry);
    }
    if (role != ROLE_INHABITANT)
        return;

    if (getClaims(id) == NULL)
    {
        ClaimEntry entry;
        entry.mId = id;
        mClaims.push_back(entry);
    }
    std::vector<boost::weak_ptr<POIInstance> >& beds = mUnclaimed[POIInstance::TYPE_BED];
    if (!beds.empty())
    {
        boost::shared_ptr<POIInstance> bed = beds.front().lock();
        if (bed != NULL)
            claimPOI(id, bed);
        beds.erase(beds.begin());
    }
    mInitialized = true;
}

void VillageDwelling::removeDweller(int role, const std::wstring& id)
{
    if (role < 0 || role >= ROLE_COUNT)
        return;
    for (size_t i = 0; i < mDwellers[role].size(); ++i)
    {
        if (mDwellers[role][i].mId == id)
        {
            mDwellers[role].erase(mDwellers[role].begin() + i);
            break;
        }
    }
    if (role != ROLE_INHABITANT)
        return;

    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        if (mClaims[i].mId != id)
            continue;
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[type].lock();
            if (poi == NULL)
                continue;
            poi->removeOwner(1);
            returnPOI(poi);
        }
        mClaims.erase(mClaims.begin() + i);
        break;
    }
}

void VillageDwelling::refreshDweller(int role, const std::wstring& id)
{
    if (role < 0 || role >= ROLE_COUNT)
        return;
    for (size_t i = 0; i < mDwellers[role].size(); ++i)
    {
        if (mDwellers[role][i].mId == id)
        {
            mDwellers[role][i].mTicksUnseen = 0;
            return;
        }
    }
}

bool VillageDwelling::hasDweller(int role, const std::wstring& id)
{
    for (size_t i = 0; i < mDwellers[role].size(); ++i)
    {
        if (mDwellers[role][i].mId == id)
            return true;
    }
    return false;
}

bool VillageDwelling::addPOI(const boost::shared_ptr<POIInstance>& poi)
{
    if (poi->isFull())
        return false;
    if (mClaims.empty() && mUnclaimed[POIInstance::TYPE_BED].empty() && poi->mType == POIInstance::TYPE_BED)
    {
        mBounds = AABB(poi->mPos.x - 32, poi->mPos.y - 12, poi->mPos.z - 32, poi->mPos.x + 32, poi->mPos.y + 12,
                       poi->mPos.z + 32);
    }
    if (poi->mType < 0 || poi->mType >= POIInstance::TYPE_COUNT || mUnclaimed[poi->mType].size() >= UNCLAIMED_LIMIT)
        return false;
    mUnclaimed[poi->mType].push_back(poi);
    poi->mVillage = this;
    return true;
}

void VillageDwelling::returnPOI(const boost::shared_ptr<POIInstance>& poi)
{
    if (mUnclaimed[poi->mType].size() < UNCLAIMED_LIMIT)
        mUnclaimed[poi->mType].push_back(poi);
}

void VillageDwelling::removePOI(const boost::shared_ptr<POIInstance>& poi)
{
    mManager->unregisterPOI(poi);
    poi->mVillage = NULL;
}

void VillageDwelling::releaseAllPOIs()
{
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[type].lock();
            if (poi != NULL)
                removePOI(poi);
        }
    }
}

void VillageDwelling::recalcBounds()
{
    mBounds = AABB(0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
    bool first = true;
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[type].lock();
            if (poi == NULL)
                continue;
            const BlockPos& pos = poi->mPos;
            if (first)
            {
                mBounds = AABB(pos.x - 32, pos.y - 12, pos.z - 32, pos.x + 32, pos.y + 12, pos.z + 32);
                first = false;
            }
            mBounds = AABB(std::min(mBounds.mMinX, static_cast<double>(pos.x)),
                           std::min(mBounds.mMinY, static_cast<double>(pos.y)),
                           std::min(mBounds.mMinZ, static_cast<double>(pos.z)),
                           std::max(mBounds.mMaxX, static_cast<double>(pos.x)),
                           std::max(mBounds.mMaxY, static_cast<double>(pos.y)),
                           std::max(mBounds.mMaxZ, static_cast<double>(pos.z)));
        }
    }
}

int VillageDwelling::countBeds()
{
    int beds = static_cast<int>(mUnclaimed[POIInstance::TYPE_BED].size());
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        if (mClaims[i].mPOIs[POIInstance::TYPE_BED].lock() != NULL)
            ++beds;
    }
    return beds;
}

bool VillageDwelling::isDead()
{
    return mInitialized && (countBeds() == 0 || mDwellers[ROLE_INHABITANT].empty());
}

bool VillageDwelling::canBreed()
{
    if (mMTick != 0 && mTick < mMTick)
        return false;
    int beds = std::max(countBeds(), 1);
    return beds > static_cast<int>(mDwellers[ROLE_INHABITANT].size());
}

void VillageDwelling::setBreedCooldown()
{
    mMTick = mTick + 3600;
}

boost::shared_ptr<POIInstance> VillageDwelling::getClosestClaimedPOI(int type, const BlockPos& pos)
{
    boost::shared_ptr<POIInstance> closest;
    float closestDistance = FLT_MAX;
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[type].lock();
        if (poi == NULL)
            continue;
        double xd = static_cast<double>(poi->mPos.x) + 0.5 - static_cast<double>(pos.x);
        double yd = static_cast<double>(poi->mPos.y) + 0.5 - static_cast<double>(pos.y);
        double zd = static_cast<double>(poi->mPos.z) + 0.5 - static_cast<double>(pos.z);
        float distance = static_cast<float>(xd * xd + yd * yd + zd * zd);
        if (distance < closestDistance)
        {
            closestDistance = distance;
            closest = poi;
        }
    }
    return closest;
}

std::vector<boost::weak_ptr<POIInstance> >* VillageDwelling::getUnclaimedPOIs(int type)
{
    return &mUnclaimed[type];
}

VillageDwelling::ClaimEntry* VillageDwelling::getClaims(const std::wstring& id)
{
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        if (mClaims[i].mId == id)
            return &mClaims[i];
    }
    return NULL;
}

boost::shared_ptr<POIInstance> VillageDwelling::getClaimedPOI(const std::wstring& id, int type)
{
    ClaimEntry* claims = getClaims(id);
    if (claims == NULL || type < 0 || type >= POIInstance::TYPE_COUNT)
        return boost::shared_ptr<POIInstance>();
    return claims->mPOIs[type].lock();
}

boost::shared_ptr<Mob> VillageDwelling::getMob(const std::wstring& id)
{
    return boost::dynamic_pointer_cast<Mob>(mManager->getLevel()->getEntityByUUID(id));
}

void VillageDwelling::spawnMobParticles(const boost::shared_ptr<Mob>& mob, const ParticleType* particle)
{
    ServerLevel* level = mManager->getLevel();
    Random* random = mob->getRandom();
    for (int i = 0; i < 5; ++i)
    {
        double x = mob->mX + static_cast<double>(random->nextFloat() * mob->mBbWidth * 2.0f) - mob->mBbWidth;
        double y = mob->mY + static_cast<double>(random->nextFloat() * mob->mBbHeight) + 1.0;
        double z = mob->mZ + static_cast<double>(random->nextFloat() * mob->mBbWidth * 2.0f) - mob->mBbWidth;
        double xSpeed = random->nextGaussian() * 0.02;
        double ySpeed = random->nextGaussian() * 0.02;
        double zSpeed = random->nextGaussian() * 0.02;
        level->sendParticles(particle, true, x, y, z, 0, xSpeed, ySpeed, zSpeed, 1.0, arrayWithLength<int>());
    }
}

void VillageDwelling::loadInfo(CompoundTag* tag)
{
    mTick = tag->getLong(L"Tick");
    mMTick = tag->getLong(L"MTick");
    mVHTime = tag->getLong(L"VHTime");
    mInitialized = tag->getBoolean(L"Initialized");
    mBounds = AABB(tag->getInt(L"X0"), tag->getInt(L"Y0"), tag->getInt(L"Z0"), tag->getInt(L"X1"),
                   tag->getInt(L"Y1"), tag->getInt(L"Z1"));
    mRaidBounds = AABB(tag->getInt(L"RX0"), tag->getInt(L"RY0"), tag->getInt(L"RZ0"), tag->getInt(L"RX1"),
                       tag->getInt(L"RY1"), tag->getInt(L"RZ1"));
    mVersion = tag->getByte(L"Version");
}

void VillageDwelling::loadDwellers(CompoundTag* tag)
{
    ListTag* roles = tag->getList(L"Dwellers", Tag::TAG_COMPOUND);
    for (int role = 0; role < roles->size() && role < ROLE_COUNT; ++role)
    {
        ListTag* actors = roles->getCompound(role)->getList(L"actors", Tag::TAG_COMPOUND);
        for (int i = 0; i < actors->size(); ++i)
        {
            CompoundTag* actor = actors->getCompound(i);
            DwellerEntry entry;
            entry.mId = actor->getString(L"ID");
            entry.mTicksUnseen = actor->getLong(L"TS");
            mDwellers[role].push_back(entry);
        }
    }
}

void VillageDwelling::loadPOIs(CompoundTag* tag)
{
    ListTag* villagers = tag->getList(L"POI", Tag::TAG_COMPOUND);
    for (int i = 0; i < villagers->size(); ++i)
    {
        CompoundTag* villagerTag = villagers->getCompound(i);
        ClaimEntry entry;
        entry.mId = villagerTag->getString(L"VillagerID");
        ListTag* instances = villagerTag->getList(L"instances", Tag::TAG_COMPOUND);
        for (int slot = 0; slot < instances->size() && slot < POIInstance::TYPE_COUNT; ++slot)
        {
            CompoundTag* instance = instances->getCompound(slot);
            if (instance->getBoolean(L"Skip"))
                continue;
            BlockPos pos(instance->getInt(L"X"), instance->getInt(L"Y"), instance->getInt(L"Z"));
            int type = instance->getInt(L"Type");
            if (type < 0 || type >= POIInstance::TYPE_COUNT)
                continue;
            boost::shared_ptr<POIInstance> poi = mManager->getPOIAt(pos);
            if (poi == NULL)
            {
                SoundEvent* sound = mManager->getSoundEventByName(instance->getString(L"SoundEvent"));
                const POIBlueprint* blueprint = mManager->getBlueprintByName(instance->getString(L"Name"), type);
                poi = boost::shared_ptr<POIInstance>(new POIInstance(
                    pos, instance->getBoolean(L"UseAABB"), instance->getString(L"Name"), type,
                    instance->getFloat(L"Radius"), instance->getLong(L"Capacity"), instance->getLong(L"Weight"), sound,
                    blueprint != NULL ? blueprint->mInitEvent : std::wstring(),
                    blueprint != NULL ? blueprint->mEndEvent : std::wstring()));
                poi->mOwnerCount = instance->getLong(L"OwnerCount");
                poi->mVillage = this;
                mManager->registerPOI(poi);
            }
            entry.mPOIs[type] = poi;
        }
        mClaims.push_back(entry);
    }
}

void VillageDwelling::load(CompoundTag* tag)
{
    if (tag->contains(L"_INFO"))
        loadInfo(tag->getCompound(L"_INFO"));
    if (tag->contains(L"_PLAYERS"))
    {
        ListTag* players = tag->getCompound(L"_PLAYERS")->getList(L"Players", Tag::TAG_COMPOUND);
        for (int i = 0; i < players->size(); ++i)
        {
            CompoundTag* player = players->getCompound(i);
            mPlayerStanding.push_back(std::make_pair(player->getString(L"ID"), player->getInt(L"S")));
        }
    }
    if (tag->contains(L"_DWELLERS"))
        loadDwellers(tag->getCompound(L"_DWELLERS"));
    if (tag->contains(L"_POI"))
        loadPOIs(tag->getCompound(L"_POI"));
    if (tag->contains(L"_RAID"))
        loadRaid(tag->getCompound(L"_RAID"));
}

CompoundTag* VillageDwelling::save()
{
    CompoundTag* tag = new CompoundTag();

    CompoundTag* info = new CompoundTag();
    info->putLong(L"Tick", mTick);
    info->putLong(L"MTick", mMTick);
    info->putLong(L"VHTime", mVHTime);
    info->putBoolean(L"Initialized", mInitialized);
    info->putInt(L"X0", static_cast<int>(mBounds.mMinX));
    info->putInt(L"Y0", static_cast<int>(mBounds.mMinY));
    info->putInt(L"Z0", static_cast<int>(mBounds.mMinZ));
    info->putInt(L"X1", static_cast<int>(mBounds.mMaxX));
    info->putInt(L"Y1", static_cast<int>(mBounds.mMaxY));
    info->putInt(L"Z1", static_cast<int>(mBounds.mMaxZ));
    info->putInt(L"RX0", static_cast<int>(mRaidBounds.mMinX));
    info->putInt(L"RY0", static_cast<int>(mRaidBounds.mMinY));
    info->putInt(L"RZ0", static_cast<int>(mRaidBounds.mMinZ));
    info->putInt(L"RX1", static_cast<int>(mRaidBounds.mMaxX));
    info->putInt(L"RY1", static_cast<int>(mRaidBounds.mMaxY));
    info->putInt(L"RZ1", static_cast<int>(mRaidBounds.mMaxZ));
    info->putByte(L"Version", static_cast<unsigned char>(mVersion));
    tag->put(L"_INFO", info);

    CompoundTag* playersTag = new CompoundTag();
    ListTag* players = new ListTag();
    for (size_t i = 0; i < mPlayerStanding.size(); ++i)
    {
        CompoundTag* player = new CompoundTag();
        player->putString(L"ID", mPlayerStanding[i].first);
        player->putInt(L"S", mPlayerStanding[i].second);
        players->add(player);
    }
    playersTag->put(L"Players", players);
    tag->put(L"_PLAYERS", playersTag);

    CompoundTag* dwellersTag = new CompoundTag();
    ListTag* roles = new ListTag();
    for (int role = 0; role < ROLE_COUNT; ++role)
    {
        CompoundTag* roleTag = new CompoundTag();
        ListTag* actors = new ListTag();
        for (size_t i = 0; i < mDwellers[role].size(); ++i)
        {
            CompoundTag* actor = new CompoundTag();
            actor->putString(L"ID", mDwellers[role][i].mId);
            actor->putLong(L"TS", mDwellers[role][i].mTicksUnseen);
            actors->add(actor);
        }
        roleTag->put(L"actors", actors);
        roles->add(roleTag);
    }
    dwellersTag->put(L"Dwellers", roles);
    tag->put(L"_DWELLERS", dwellersTag);

    CompoundTag* poiTag = new CompoundTag();
    ListTag* villagers = new ListTag();
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        CompoundTag* villagerTag = new CompoundTag();
        villagerTag->putString(L"VillagerID", mClaims[i].mId);
        ListTag* instances = new ListTag();
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            CompoundTag* instance = new CompoundTag();
            boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[type].lock();
            if (poi == NULL)
            {
                instance->putBoolean(L"Skip", true);
            }
            else
            {
                instance->putInt(L"X", poi->mPos.x);
                instance->putInt(L"Y", poi->mPos.y);
                instance->putInt(L"Z", poi->mPos.z);
                instance->putString(L"Name", poi->mName);
                instance->putInt(L"Type", poi->mType);
                instance->putBoolean(L"UseAABB", poi->mUseAABB);
                instance->putFloat(L"Radius", poi->mRadius);
                instance->putLong(L"OwnerCount", poi->mOwnerCount);
                instance->putLong(L"Capacity", poi->mCapacity);
                instance->putLong(L"Weight", poi->mWeight);
                if (poi->mSoundEvent != NULL)
                    instance->putString(L"SoundEvent", poi->mSoundEvent->getName());
                instance->putBoolean(L"Skip", false);
            }
            instances->add(instance);
        }
        villagerTag->put(L"instances", instances);
        villagers->add(villagerTag);
    }
    poiTag->put(L"POI", villagers);
    tag->put(L"_POI", poiTag);

    if (mRaid != NULL && mRaid->getState() != Raid::STATE_OVER)
    {
        CompoundTag* raidTag = new CompoundTag();
        CompoundTag* raid = new CompoundTag();
        mRaid->save(raid);
        raidTag->put(L"Raid", raid);
        tag->put(L"_RAID", raidTag);
    }
    tag->putString(L"uuid", mUuid);
    return tag;
}

Raid* VillageDwelling::getRaid()
{
    return mRaid;
}

const AABB& VillageDwelling::getRaidBounds()
{
    return mRaidBounds;
}

void VillageDwelling::tryCreateRaid()
{
    ServerLevel* level = mManager->getLevel();
    if (mRaid != NULL || level->getDifficulty() == Difficulty::PEACEFUL)
        return;
    mRaidBounds = AABB(mBounds.mMinX - RAID_AREA_GROWTH, mBounds.mMinY - RAID_AREA_GROWTH,
                       mBounds.mMinZ - RAID_AREA_GROWTH, mBounds.mMaxX + RAID_AREA_GROWTH,
                       mBounds.mMaxY + RAID_AREA_GROWTH, mBounds.mMaxZ + RAID_AREA_GROWTH);
    createRaid(level->getDifficulty());
}

void VillageDwelling::createRaid(const Difficulty* difficulty)
{
    delete mRaid;
    mRaid = new Raid(this, 300, 40, 600, difficulty, 5);
}

void VillageDwelling::deleteRaid()
{
    delete mRaid;
    mRaid = NULL;
}

void VillageDwelling::loadRaid(CompoundTag* tag)
{
    if (!tag->contains(L"Raid"))
    {
        deleteRaid();
        return;
    }
    if (mRaid == NULL)
        createRaid(NULL);
    mRaid->load(tag->getCompound(L"Raid"));
}

void VillageDwelling::tickRaid()
{
    if (mRaid == NULL)
        return;
    ServerLevel* level = mManager->getLevel();
    if (mRaid->getState() == Raid::STATE_WAVE_IN_PROGRESS && mRaid->getTicksInState() > RAID_TIMEOUT)
    {
        for (size_t i = 0; i < level->mPlayers.size(); ++i)
        {
            boost::shared_ptr<Player> player = level->mPlayers[i];
            Vec3* pos = player->getPos(0.0f);
            if (containsGrown(mRaidBounds, 0.0, pos->x, pos->y, pos->z))
                player->displayClientMessage(IDS_RAID_EXPIRED, true);
        }
        deleteRaid();
        return;
    }
    if (mRaid->getState() == Raid::STATE_OVER)
    {
        deleteRaid();
        return;
    }
    if (level->getDifficulty() == Difficulty::PEACEFUL)
    {
        const std::vector<std::wstring>& raiders = mRaid->getRaiders();
        for (size_t i = 0; i < raiders.size(); ++i)
        {
            boost::shared_ptr<Entity> raider = level->getEntityByUUID(raiders[i]);
            if (raider != NULL)
                raider->remove();
        }
        deleteRaid();
        return;
    }
    if (mRaid->getState() == Raid::STATE_PREPARING && mTick > mNextRaidBellTick)
    {
        mNextRaidBellTick = mTick + Mth::nextInt(level->mRandom, 60, 100);
        ringBellsForRaid();
    }
    mRaid->tick();
}

void VillageDwelling::ringBellsForRaid()
{
    ServerLevel* level = mManager->getLevel();
    std::vector<BlockPos> bells;
    for (size_t i = 0; i < mClaims.size(); ++i)
    {
        boost::shared_ptr<POIInstance> poi = mClaims[i].mPOIs[POIInstance::TYPE_MEETING].lock();
        if (poi != NULL && std::find(bells.begin(), bells.end(), poi->mPos) == bells.end())
            bells.push_back(poi->mPos);
    }
    std::vector<boost::weak_ptr<POIInstance> >& unclaimed = mUnclaimed[POIInstance::TYPE_MEETING];
    for (size_t i = 0; i < unclaimed.size(); ++i)
    {
        boost::shared_ptr<POIInstance> poi = unclaimed[i].lock();
        if (poi != NULL && std::find(bells.begin(), bells.end(), poi->mPos) == bells.end())
            bells.push_back(poi->mPos);
    }
    for (size_t i = 0; i < bells.size(); ++i)
    {
        boost::shared_ptr<BellBlockEntity> bell =
            boost::dynamic_pointer_cast<BellBlockEntity>(level->getBlockEntity(bells[i]));
        if (bell == NULL)
            continue;
        bell->ring(Direction::from2DDataValue(level->mRandom->nextInt(4)), level, false);
    }
}

void VillageDwelling::applyHeroOfTheVillage()
{
    ServerLevel* level = mManager->getLevel();
    for (size_t i = 0; i < level->mPlayers.size(); ++i)
    {
        boost::shared_ptr<Player> player = level->mPlayers[i];
        Vec3* pos = player->getPos(0.0f);
        if (containsGrown(mRaidBounds, 0.0, pos->x, pos->y, pos->z))
            player->addEffect(new MobEffectInstance(MobEffects::HERO_OF_THE_VILLAGE, 260),
                              boost::shared_ptr<Entity>());
    }
}

bool VillageDwelling::pickRaidSpawnPoint(int failures, double& x, double& y, double& z, bool& valid)
{
    valid = true;
    switch (failures)
    {
    case 0:
        return findRaidSpawnPointAround(16.0f, 1.0f, false, true, x, y, z);
    case 1:
        return findPlayerCentricRaidSpawnPoint(false, x, y, z);
    case 2:
        return findRaidSpawnPointAround(0.0f, 1.0f, false, true, x, y, z);
    case 3:
        return findRaidSpawnPointAround(1.0f, 0.5f, false, false, x, y, z);
    case 4:
        return findRaidSpawnPointAround(8.0f, 1.0f, false, false, x, y, z);
    case 5:
        return findRaidSpawnPointAround(8.0f, 1.0f, true, false, x, y, z);
    default:
        valid = false;
        return true;
    }
}

void VillageDwelling::getRandomEdgeOffset(double& x, double& y, double& z)
{
    double sizeX = mBounds.mMaxX - mBounds.mMinX;
    double sizeZ = mBounds.mMaxZ - mBounds.mMinZ;
    Random* random = mManager->getLevel()->mRandom;
    float perimeter = static_cast<float>(sizeX + sizeX + sizeZ + sizeZ);
    float along = random->nextFloat() * perimeter;
    double pointX;
    double pointZ;
    if (along <= static_cast<float>(sizeX))
    {
        pointX = static_cast<double>(along) + mBounds.mMinX;
        pointZ = mBounds.mMaxZ;
    }
    else
    {
        int side = 0;
        float sideLength = static_cast<float>(sizeX);
        bool alongZ = true;
        do
        {
            along -= sideLength;
            sideLength = static_cast<float>(alongZ ? sizeZ : sizeX);
            alongZ = !alongZ;
            ++side;
        } while (sideLength < along);
        switch (side)
        {
        case 1:
            pointX = mBounds.mMaxX;
            pointZ = mBounds.mMaxZ - static_cast<double>(along);
            break;
        case 2:
            pointX = mBounds.mMaxX - static_cast<double>(along);
            pointZ = mBounds.mMinZ;
            break;
        case 3:
            pointX = mBounds.mMinX;
            pointZ = static_cast<double>(along) + mBounds.mMinZ;
            break;
        default:
            x = 0.0;
            y = 0.0;
            z = 0.0;
            return;
        }
    }
    x = pointX - centreX(mBounds);
    y = 0.0;
    z = pointZ - centreZ(mBounds);
}

bool VillageDwelling::findRaidSpawnPointAround(float distance, float factor, bool useHeightmap, bool fromEdge,
                                               double& x, double& y, double& z)
{
    ServerLevel* level = mManager->getLevel();
    for (int attempt = 0; attempt < 10; ++attempt)
    {
        double dirX;
        double dirY;
        double dirZ;
        getRandomEdgeOffset(dirX, dirY, dirZ);
        double length = std::sqrt(dirX * dirX + dirY * dirY + dirZ * dirZ);
        double normX = 0.0;
        double normY = 0.0;
        double normZ = 0.0;
        if (length >= 1.0E-4)
        {
            normX = dirX / length;
            normY = dirY / length;
            normZ = dirZ / length;
        }
        double offsetX;
        double offsetY;
        double offsetZ;
        if (fromEdge)
        {
            offsetX = normX * distance + dirX * factor;
            offsetY = normY * distance + dirY * factor;
            offsetZ = normZ * distance + dirZ * factor;
        }
        else
        {
            double scale = static_cast<double>(distance * factor);
            offsetX = normX * scale;
            offsetY = normY * scale;
            offsetZ = normZ * scale;
        }
        double pointX = centreX(mBounds) + offsetX;
        double pointY = centreY(mBounds) + offsetY;
        double pointZ = centreZ(mBounds) + offsetZ;
        if (useHeightmap)
        {
            BlockPos top = level->getHeightmapPos(BlockPos(Mth::floor(pointX), Mth::floor(pointY), Mth::floor(pointZ)));
            pointX = top.x;
            pointY = top.y;
            pointZ = top.z;
        }
        if (Raid::findSpawnPos(level, level->mRandom, pointX, pointY, pointZ, 8, 8, 10))
        {
            x = pointX;
            y = pointY;
            z = pointZ;
            return true;
        }
    }
    return false;
}

bool VillageDwelling::findPlayerCentricRaidSpawnPoint(bool useHeightmap, double& x, double& y, double& z)
{
    ServerLevel* level = mManager->getLevel();
    double cx = centreX(mBounds);
    double cy = centreY(mBounds);
    double cz = centreZ(mBounds);
    boost::shared_ptr<Player> farthest;
    float farthestDistance = FLT_MIN;
    for (size_t i = 0; i < level->mPlayers.size(); ++i)
    {
        boost::shared_ptr<Player> player = level->mPlayers[i];
        Vec3* pos = player->getPos(0.0f);
        if (!containsGrown(mBounds, 16.0, pos->x, cy, pos->z))
            continue;
        double dx = cx - pos->x;
        double dz = cz - pos->z;
        float distance = static_cast<float>(dx * dx + dz * dz);
        if (distance > farthestDistance)
        {
            farthestDistance = distance;
            farthest = player;
        }
    }
    if (farthest == NULL)
        return false;

    Random* random = level->mRandom;
    for (int attempt = 0; attempt < 10; ++attempt)
    {
        float distance = 32.0f + random->nextFloat() * 16.0f;
        Vec3* playerPos = farthest->getPos(0.0f);
        double px = playerPos->x;
        double py = cy;
        double pz = playerPos->z;
        float angle = random->nextFloat() * 360.0f;
        double offsetX = static_cast<double>(distance) * static_cast<double>(Mth::cos(angle));
        double offsetZ = static_cast<double>(distance) * static_cast<double>(Mth::sin(angle));
        double pointX = px + offsetX;
        double pointY = py;
        double pointZ = pz + offsetZ;

        double dirX = px - cx;
        double dirZ = pz - cz;
        double length = std::sqrt(dirX * dirX + dirZ * dirZ);
        double normX = 0.0;
        double normZ = 0.0;
        if (length >= 1.0E-4)
        {
            normX = dirX / length;
            normZ = dirZ / length;
        }
        float dot = static_cast<float>((pointX - px) * normX + (pointZ - pz) * normZ);
        if (dot < 0.0f)
        {
            double twice = static_cast<double>(dot + dot);
            pointX -= normX * twice;
            pointZ -= normZ * twice;
        }
        if (useHeightmap)
        {
            BlockPos top = level->getHeightmapPos(BlockPos(Mth::floor(pointX), Mth::floor(pointY), Mth::floor(pointZ)));
            pointX = top.x;
            pointY = top.y;
            pointZ = top.z;
        }
        if (Raid::findSpawnPos(level, random, pointX, pointY, pointZ, 8, 8, 10))
        {
            x = pointX;
            y = pointY;
            z = pointZ;
            return true;
        }
    }
    return false;
}

void VillageDwelling::spawnRaidGroup(double x, double y, double z, int wave, std::vector<std::wstring>& raiders)
{
    Raid::spawnGroup(mManager->getLevel(), wave, x, y, z, true, raiders);
}

void VillageDwelling::registerRaiders(std::vector<std::wstring>& raiders)
{
    ServerLevel* level = mManager->getLevel();
    std::vector<std::wstring> riders;
    for (size_t i = 0; i < raiders.size(); ++i)
    {
        boost::shared_ptr<Mob> mob = boost::dynamic_pointer_cast<Mob>(level->getEntityByUUID(raiders[i]));
        if (mob == NULL)
            continue;
        if (mob->getDweller() != NULL)
            mob->getDweller()->setVillageById(mUuid);
        std::vector<boost::weak_ptr<Entity> >* passengers = mob->getPassengers();
        if (passengers == NULL || passengers->empty())
            continue;
        boost::shared_ptr<Mob> rider = boost::dynamic_pointer_cast<Mob>((*passengers)[0].lock());
        if (rider == NULL)
            continue;
        rider->setDespawnProtected();
        Raid::addRaider(riders, rider->getUUID());
        if (rider->getDweller() != NULL)
            rider->getDweller()->setVillageById(mUuid);
    }
    for (size_t i = 0; i < riders.size(); ++i)
        Raid::addRaider(raiders, riders[i]);
}

bool VillageDwelling::isRaiderInVillage(const std::wstring& id)
{
    return hasDweller(ROLE_HOSTILE, id);
}

#ifdef MINECRAFT_PC
void VillageDwelling::soundTheAlarm()
{
    if (mAggressors.empty())
        return;
    ServerLevel* level = mManager->getLevel();
    for (size_t i = 0; i < level->mPlayers.size(); ++i)
    {
        boost::shared_ptr<Player> player = level->mPlayers[i];
        std::wstring id = player->getUUID();
        bool isAggressor = false;
        for (size_t j = 0; j < mAggressors.size(); ++j)
        {
            if (mAggressors[j].mId == id)
                isAggressor = true;
        }
        if (isAggressor)
            continue;
        if (std::find(mAlarmPlayers.begin(), mAlarmPlayers.end(), id) != mAlarmPlayers.end())
            continue;
        Vec3* pos = player->getPos(0.0f);
        if (!containsGrown(mBounds, 16.0, pos->x, pos->y, pos->z))
            continue;
        player->awardStat(GenericStats::soundTheAlarm(), GenericStats::param_noArgs());
        mAlarmPlayers.push_back(id);
    }
}
#endif

void VillageDwelling::playRaidHorn(double x, double y, double z)
{
    ServerLevel* level = mManager->getLevel();
    boost::shared_ptr<Player> player = level->getNearestPlayer(x, y, z, 1024.0, false, -1.0);
    if (player == NULL)
        return;
    player->mLevel->playSound(boost::shared_ptr<Player>(), x, y, z, SoundEvents::RAID_HORN, SoundSource::eSoundSource_Ambient, 10000.0f,
                              1.0f, 16.0f);
}

void VillageDwelling::updateRaidLocation(const std::vector<std::wstring>& raiders)
{
    ServerLevel* level = mManager->getLevel();
    std::vector<boost::shared_ptr<Entity> > found;
    for (size_t i = 0; i < raiders.size(); ++i)
    {
        boost::shared_ptr<Entity> raider = level->getEntityByUUID(raiders[i]);
        if (raider != NULL)
            found.push_back(raider);
    }
    if (found.empty())
        return;
    boost::shared_ptr<Entity> chosen = found[level->mRandom->nextInt(static_cast<int>(found.size()))];
    playRaidHorn(chosen->mX, chosen->mY, chosen->mZ);
}

void VillageDwelling::onRaidVictory()
{
    ServerLevel* level = mManager->getLevel();
    long long time = level->getGameTime();
    mVHTime = time - time % 24000 + 96000;
    for (size_t i = 0; i < level->mPlayers.size(); ++i)
    {
        boost::shared_ptr<Player> player = level->mPlayers[i];
        Vec3* pos = player->getPos(0.0f);
        if (containsGrown(mRaidBounds, 0.0, pos->x, pos->y, pos->z))
            level->broadcastEntityEvent(player, 42, 0);
    }
}

VillageManager::VillageManager(const std::wstring& id)
    : SavedData(id),
      mLevel(NULL),
      mTickCount(0),
      mTraderSchedule(NULL)
{
    initBlueprints();
}

void VillageManager::setLevel(ServerLevel* level)
{
    mLevel = level;
    if (mTraderSchedule != NULL)
    {
        mLevel->getTraderSpawner()->load(mTraderSchedule);
        delete mTraderSchedule;
        mTraderSchedule = NULL;
    }
}

ServerLevel* VillageManager::getLevel()
{
    return mLevel;
}

long long VillageManager::getTickCount()
{
    return mTickCount;
}

void VillageManager::initBlueprints()
{
    struct JobSite
    {
        Block* block;
        const wchar_t* name;
        const wchar_t* initEvent;
        SoundEvent* sound;
        long long weight;
    };
    const JobSite jobSites[] = {
        {Blocks::lectern, L"librarian", L"minecraft:become_librarian", SoundEvents::ITEM_BOOK_PUT, 8},
        {Blocks::composter, L"farmer", L"minecraft:become_farmer", SoundEvents::COMPOSTER_FILL, 1},
        {Blocks::grindstone, L"weaponsmith", L"minecraft:become_weaponsmith", SoundEvents::GRINDSTONE_USE, 5},
        {Blocks::blast_furnace, L"armorer", L"minecraft:become_armorer", SoundEvents::FIRE_AMBIENT, 5},
        {Blocks::lit_blast_furnace, L"armorer", L"minecraft:become_armorer", SoundEvents::FIRE_AMBIENT, 5},
        {Blocks::smoker, L"butcher", L"minecraft:become_butcher", SoundEvents::FIRE_AMBIENT, 5},
        {Blocks::lit_smoker, L"butcher", L"minecraft:become_butcher", SoundEvents::FIRE_AMBIENT, 5},
        {Blocks::fletching_table, L"fletcher", L"minecraft:become_fletcher", SoundEvents::WOOD_BREAK, 5},
        {Blocks::cartography_table, L"cartographer", L"minecraft:become_cartographer",
         SoundEvents::CARTOGRAPHY_TABLE_TAKE_RESULT, 6},
        {Blocks::brewing_stand, L"cleric", L"minecraft:become_cleric", SoundEvents::BREWING_STAND_BREW, 8},
        {Blocks::smithing_table, L"toolsmith", L"minecraft:become_toolsmith", SoundEvents::ANVIL_USE, 5},
        {Blocks::cauldron, L"leatherworker", L"minecraft:become_leatherworker", SoundEvents::BUCKET_FILL, 5},
        {Blocks::barrel, L"fisherman", L"minecraft:become_fisherman", SoundEvents::BARREL_OPEN, 3},
        {Blocks::loom, L"shepherd", L"minecraft:become_sheperd", SoundEvents::UI_LOOM_TAKE_RESULT, 3},
        {Blocks::stonecutter, L"mason", L"minecraft:become_mason", SoundEvents::UI_STONECUTTER_TAKE_RESULT, 3},
    };

    POIBlueprint bed;
    bed.mBlock = Blocks::bed;
    bed.mName = L"villager";
    bed.mSoundEvent = NULL;
    bed.mType = POIInstance::TYPE_BED;
    bed.mRadius = 0.75f;
    bed.mCapacity = 1;
    bed.mWeight = 1;
    bed.mUseAABB = true;
    mBlueprints.push_back(bed);

    POIBlueprint bell;
    bell.mBlock = Blocks::bell;
    bell.mName = L"villager";
    bell.mSoundEvent = NULL;
    bell.mType = POIInstance::TYPE_MEETING;
    bell.mRadius = 7.0f;
    bell.mCapacity = 20;
    bell.mWeight = 1;
    bell.mUseAABB = false;
    mBlueprints.push_back(bell);

    for (size_t i = 0; i < sizeof(jobSites) / sizeof(jobSites[0]); ++i)
    {
        POIBlueprint blueprint;
        blueprint.mBlock = jobSites[i].block;
        blueprint.mName = jobSites[i].name;
        blueprint.mInitEvent = jobSites[i].initEvent;
        blueprint.mEndEvent = L"minecraft:become_unskilled";
        blueprint.mSoundEvent = jobSites[i].sound;
        blueprint.mType = POIInstance::TYPE_JOB_SITE;
        blueprint.mRadius = 2.0f;
        blueprint.mCapacity = 1;
        blueprint.mWeight = jobSites[i].weight;
        blueprint.mUseAABB = false;
        mBlueprints.push_back(blueprint);
    }
}

const POIBlueprint* VillageManager::getBlueprint(const Block* block)
{
    for (size_t i = 0; i < mBlueprints.size(); ++i)
    {
        if (mBlueprints[i].mBlock == block)
            return &mBlueprints[i];
    }
    return NULL;
}

const POIBlueprint* VillageManager::getBlueprintByName(const std::wstring& name, int type)
{
    for (size_t i = 0; i < mBlueprints.size(); ++i)
    {
        if (mBlueprints[i].mType == type && mBlueprints[i].mName == name)
            return &mBlueprints[i];
    }
    return NULL;
}

bool VillageManager::isPOIBlock(const BlockState* state)
{
    if (state->getBlock() == Blocks::bed)
        return state->getValue(BedBlock::PART) == &gBedHead && !state->getValue(BedBlock::OCCUPIED);
    return getBlueprint(state->getBlock()) != NULL;
}

SoundEvent* VillageManager::getSoundEventByName(const std::wstring& name)
{
    if (name.empty())
        return NULL;
    for (size_t i = 0; i < mBlueprints.size(); ++i)
    {
        if (mBlueprints[i].mSoundEvent != NULL && mBlueprints[i].mSoundEvent->getName() == name)
            return mBlueprints[i].mSoundEvent;
    }
    return NULL;
}

void VillageManager::tick()
{
    if (mLevel == NULL)
        return;
    ++mTickCount;

    std::vector<boost::shared_ptr<VillageDwelling> > villages = mVillages;
    for (size_t i = 0; i < villages.size(); ++i)
    {
        const AABB& bounds = villages[i]->mBounds;
        if (mLevel->hasChunkAt(BlockPos(centreX(bounds), centreY(bounds), centreZ(bounds))))
            villages[i]->tick(mTickCount);
    }
    removeDeadVillages();

    if (!mScanQueue.empty())
    {
        BlockPos pos = mScanQueue.back();
        scanAround(pos);
        mScanQueue.pop_back();
    }
    placeNewPOIs();

    if (!mVillages.empty() || mTickCount % 400 == 0)
        setDirty();
}

void VillageManager::queueScan(const BlockPos& pos)
{
    if (mScanQueue.size() >= SCAN_QUEUE_LIMIT)
        return;
    for (size_t i = 0; i < mScanQueue.size(); ++i)
    {
        if (mScanQueue[i] == pos)
            return;
    }
    mScanQueue.push_back(pos);
}

void VillageManager::scanAround(const BlockPos& pos)
{
    for (int x = pos.x - 16; x < pos.x + 16; ++x)
    {
        for (int y = pos.y - 4; y < pos.y + 4; ++y)
        {
            for (int z = pos.z - 16; z < pos.z + 16; ++z)
            {
                BlockPos blockPos(x, y, z);
                const BlockState* state = mLevel->getBlockState(blockPos);
                if (!isPOIBlock(state) || getPOIAt(blockPos) != NULL)
                    continue;
                createPOI(blockPos, getBlueprint(state->getBlock()));
            }
        }
    }
}

void VillageManager::createPOI(const BlockPos& pos, const POIBlueprint* blueprint)
{
    if (blueprint == NULL)
        return;
    boost::shared_ptr<POIInstance> poi(new POIInstance(pos, blueprint->mUseAABB, blueprint->mName, blueprint->mType,
                                                       blueprint->mRadius, blueprint->mCapacity, blueprint->mWeight,
                                                       blueprint->mSoundEvent, blueprint->mInitEvent,
                                                       blueprint->mEndEvent));
    mNewPOIs.push_back(poi);
}

void VillageManager::placeNewPOIs()
{
    for (size_t i = 0; i < mNewPOIs.size(); ++i)
    {
        if (mNewPOIs[i]->mType == POIInstance::TYPE_BED)
            placeBed(mNewPOIs[i]);
        else
            placeOther(mNewPOIs[i]);
    }
    mNewPOIs.clear();
}

void VillageManager::placeBed(const boost::shared_ptr<POIInstance>& poi)
{
    if (poi->isFull())
        return;
    boost::shared_ptr<VillageDwelling> village = getClosestVillage(poi->mPos, POI_VILLAGE_RADIUS);
    if (village != NULL)
    {
        if (village->addPOI(poi))
            registerPOI(poi);
        return;
    }
    village = boost::shared_ptr<VillageDwelling>(new VillageDwelling(this, Mth::createInsecureUUID(mLevel->mRandom)));
    if (village->addPOI(poi))
        registerPOI(poi);
    mVillages.push_back(village);
    setDirty();
}

void VillageManager::placeOther(const boost::shared_ptr<POIInstance>& poi)
{
    if (poi->isFull())
        return;
    boost::shared_ptr<VillageDwelling> village = getClosestVillage(poi->mPos, POI_VILLAGE_RADIUS);
    if (village != NULL && village->addPOI(poi))
        registerPOI(poi);
}

void VillageManager::removeDeadVillages()
{
    size_t i = 0;
    while (i < mVillages.size())
    {
        boost::shared_ptr<VillageDwelling> village = mVillages[i];
        if (!village->isDead())
        {
            ++i;
            continue;
        }
        village->releaseAllPOIs();
        for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
        {
            std::vector<boost::weak_ptr<POIInstance> >* unclaimed = village->getUnclaimedPOIs(type);
            for (size_t j = 0; j < unclaimed->size(); ++j)
            {
                boost::shared_ptr<POIInstance> poi = (*unclaimed)[j].lock();
                if (poi != NULL)
                    unregisterPOI(poi);
            }
        }
        mVillages.erase(mVillages.begin() + i);
        setDirty();
    }
}

boost::shared_ptr<VillageDwelling> VillageManager::getVillageByUuid(const std::wstring& uuid)
{
    for (size_t i = 0; i < mVillages.size(); ++i)
    {
        if (mVillages[i]->mUuid == uuid)
            return mVillages[i];
    }
    return boost::shared_ptr<VillageDwelling>();
}

boost::shared_ptr<VillageDwelling> VillageManager::getClosestVillage(const BlockPos& pos, int radius)
{
    boost::shared_ptr<VillageDwelling> closest;
    int closestDistance = INT_MAX;
    for (size_t i = 0; i < mVillages.size(); ++i)
    {
        const AABB& bounds = mVillages[i]->mBounds;
        double dx = static_cast<double>(pos.x) - centreX(bounds);
        double dy = static_cast<double>(pos.y) - centreY(bounds);
        double dz = static_cast<double>(pos.z) - centreZ(bounds);
        int distance = static_cast<int>(dx * dx + dy * dy + dz * dz);
        if (distance < closestDistance && containsGrown(bounds, radius, pos.x, pos.y, pos.z))
        {
            closest = mVillages[i];
            closestDistance = distance;
        }
    }
    return closest;
}

boost::shared_ptr<VillageDwelling> VillageManager::getClosestRaidedVillage(const BlockPos& pos)
{
    boost::shared_ptr<VillageDwelling> closest;
    float closestDistance = FLT_MAX;
    for (size_t i = 0; i < mVillages.size(); ++i)
    {
        if (mVillages[i]->getRaid() == NULL)
            continue;
        const AABB& bounds = mVillages[i]->mBounds;
        double dx = static_cast<double>(pos.x) - centreX(bounds);
        double dy = static_cast<double>(pos.y) - centreY(bounds);
        double dz = static_cast<double>(pos.z) - centreZ(bounds);
        float distance = static_cast<float>(dx * dx + dy * dy + dz * dz);
        if (distance < closestDistance)
        {
            closest = mVillages[i];
            closestDistance = distance;
        }
    }
    return closest;
}

boost::shared_ptr<POIInstance> VillageManager::getPOIAt(const BlockPos& pos)
{
    for (int type = 0; type < POIInstance::TYPE_COUNT; ++type)
    {
        for (size_t i = 0; i < mPOIs[type].size(); ++i)
        {
            if (mPOIs[type][i]->mPos == pos)
                return mPOIs[type][i];
        }
    }
    return boost::shared_ptr<POIInstance>();
}

void VillageManager::registerPOI(const boost::shared_ptr<POIInstance>& poi)
{
    mPOIs[poi->mType].push_back(poi);
}

void VillageManager::unregisterPOI(const boost::shared_ptr<POIInstance>& poi)
{
    std::vector<boost::shared_ptr<POIInstance> >& pois = mPOIs[poi->mType];
    for (size_t i = 0; i < pois.size(); ++i)
    {
        if (pois[i] == poi)
        {
            pois.erase(pois.begin() + i);
            return;
        }
    }
}

void VillageManager::load(CompoundTag* tag)
{
    mTickCount = tag->getInt(L"Tick");
    delete mTraderSchedule;
    mTraderSchedule = tag->copy();
    ListTag* list = tag->getList(L"Villages", Tag::TAG_COMPOUND);
    for (int i = 0; i < list->size(); ++i)
    {
        CompoundTag* villageTag = list->getCompound(i);
        if (!villageTag->contains(L"_INFO"))
            continue;
        boost::shared_ptr<VillageDwelling> village(new VillageDwelling(this, villageTag->getString(L"uuid")));
        village->load(villageTag);
        mVillages.push_back(village);
    }
}

CompoundTag* VillageManager::save(CompoundTag* tag)
{
    tag->putInt(L"Tick", mTickCount);
    ListTag* list = new ListTag();
    for (size_t i = 0; i < mVillages.size(); ++i)
        list->add(mVillages[i]->save());
    tag->put(L"Villages", list);
    if (mLevel != NULL)
        mLevel->getTraderSpawner()->save(tag);
    return tag;
}

std::wstring VillageManager::getFileId(Dimension* dimension)
{
    return L"villages" + dimension->getType()->getFileSuffix();
}
