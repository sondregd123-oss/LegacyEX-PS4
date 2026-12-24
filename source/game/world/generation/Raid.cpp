#include "game/world/generation/Raid.hpp"

#include <boost/shared_ptr.hpp>

#include "game/core/Difficulty.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/Mth.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/data/StringTag.hpp"
#include "game/data/Tag.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/MobSpawnPlacements.hpp"
#include "game/entity/mob/NaturalMobSpawner.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/generation/VillageManager.hpp"

namespace
{
struct RaidGroupEntry
{
    unsigned long long mType;
    int mCount;
    const wchar_t* mEvent;
};

const wchar_t* const SPAWN_FOR_RAID = L"minecraft:spawn_for_raid";
const wchar_t* const SPAWN_WITH_PILLAGER_RIDER = L"minecraft:spawn_for_raid_with_pillager_rider";
const wchar_t* const SPAWN_WITH_EVOKER_RIDER = L"minecraft:spawn_for_raid_with_evoker_rider";

const RaidGroupEntry WAVE_1[] = {{EntityType::PILLAGER, 4, SPAWN_FOR_RAID}};
const RaidGroupEntry WAVE_2[] = {{EntityType::PILLAGER, 3, SPAWN_FOR_RAID},
                                 {EntityType::VINDICATION_ILLAGER, 2, SPAWN_FOR_RAID}};
const RaidGroupEntry WAVE_3[] = {{EntityType::PILLAGER, 3, SPAWN_FOR_RAID}, {EntityType::RAVAGER, 1, SPAWN_FOR_RAID}};
const RaidGroupEntry WAVE_4[] = {{EntityType::WITCH, 3, SPAWN_FOR_RAID}, {EntityType::PILLAGER, 3, SPAWN_FOR_RAID}};
const RaidGroupEntry WAVE_5[] = {{EntityType::VINDICATION_ILLAGER, 4, SPAWN_FOR_RAID},
                                 {EntityType::EVOCATION_ILLAGER, 1, SPAWN_FOR_RAID},
                                 {EntityType::RAVAGER, 1, SPAWN_FOR_RAID},
                                 {EntityType::RAVAGER, 1, SPAWN_WITH_PILLAGER_RIDER}};
const RaidGroupEntry WAVE_6[] = {{EntityType::PILLAGER, 5, SPAWN_FOR_RAID},
                                 {EntityType::VINDICATION_ILLAGER, 2, SPAWN_FOR_RAID},
                                 {EntityType::EVOCATION_ILLAGER, 1, SPAWN_FOR_RAID}};
const RaidGroupEntry WAVE_7[] = {{EntityType::VINDICATION_ILLAGER, 6, SPAWN_FOR_RAID},
                                 {EntityType::WITCH, 1, SPAWN_FOR_RAID},
                                 {EntityType::EVOCATION_ILLAGER, 2, SPAWN_FOR_RAID},
                                 {EntityType::RAVAGER, 1, SPAWN_FOR_RAID},
                                 {EntityType::RAVAGER, 1, SPAWN_WITH_PILLAGER_RIDER},
                                 {EntityType::RAVAGER, 1, SPAWN_WITH_EVOKER_RIDER}};

struct RaidGroup
{
    const RaidGroupEntry* mEntries;
    int mCount;
};

const RaidGroup RAID_GROUPS[] = {{WAVE_1, 1}, {WAVE_2, 2}, {WAVE_3, 2}, {WAVE_4, 2},
                                 {WAVE_5, 4}, {WAVE_6, 3}, {WAVE_7, 6}};
const int RAID_GROUP_COUNT = sizeof(RAID_GROUPS) / sizeof(RAID_GROUPS[0]);

bool hasCollision(Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    const AABB* box = state->getClipAABB(level, pos);
    return box != NULL && box->getSize() != 0.0;
}

bool findStandingY(Level* level, double x, double& y, double z, int verticalRange)
{
    float startY = static_cast<float>(y);
    BlockPos pos(Mth::floor(x), Mth::floor(y), Mth::floor(z));
    bool solid = hasCollision(level, pos);
    const Block* block = level->getBlockState(pos)->getBlock();
    bool solidAbove = hasCollision(level, pos.above());
    if (block != Blocks::air && !solidAbove && solid)
    {
        y = static_cast<double>(pos.y + 1);
        return true;
    }

    int bottom = static_cast<int>(startY) - verticalRange - 1;
    while (pos.y >= bottom)
    {
        bool solidHere = hasCollision(level, pos);
        const Block* blockHere = level->getBlockState(pos)->getBlock();
        if (!solidAbove && solidHere && blockHere != Blocks::air)
        {
            y = static_cast<double>(pos.y + 1);
            return true;
        }
        pos = BlockPos(pos.x, pos.y - 1, pos.z);
        solidAbove = solidHere;
    }

    pos = BlockPos(pos.x, static_cast<int>(y), pos.z);
    int top = static_cast<int>(startY) + verticalRange;
    bool solidBelow = solid;
    while (pos.y < top)
    {
        pos = BlockPos(pos.x, pos.y + 1, pos.z);
        bool solidHere = hasCollision(level, pos);
        const Block* blockBelow = level->getBlockState(pos.below())->getBlock();
        if (!solidHere && solidBelow && blockBelow != Blocks::air)
        {
            y = static_cast<double>(pos.y);
            return true;
        }
        solidBelow = solidHere;
    }
    return false;
}
}

Raid::Raid(VillageDwelling* village, int preparationTicks, int groupCompleteDelay, int locationUpdateInterval,
           const Difficulty* difficulty, int maxSpawnFailures)
    : mVillage(village),
      mState(STATE_PREPARING),
      mWavesDone(0),
      mNumWaves(0),
      mTicksInState(0),
      mPreparationTicks(preparationTicks),
      mGroupCompleteDelayBase(groupCompleteDelay),
      mGroupCompleteDelay(groupCompleteDelay),
      mLocationUpdateIntervalBase(locationUpdateInterval),
      mLocationUpdateInterval(locationUpdateInterval),
      mSpawnX(0.0),
      mSpawnY(0.0),
      mSpawnZ(0.0),
      mWaveSize(0),
      mMaxSpawnFailures(static_cast<unsigned char>(maxSpawnFailures)),
      mSpawnFailures(0)
{
    if (difficulty == Difficulty::EASY)
        mNumWaves = 3;
    else if (difficulty == Difficulty::NORMAL)
        mNumWaves = 5;
    else if (difficulty == Difficulty::HARD)
        mNumWaves = 7;
}

void Raid::setState(int state)
{
    mState = state;
    mTicksInState = 0;
    mLocationUpdateInterval = mLocationUpdateIntervalBase;
    mGroupCompleteDelay = mGroupCompleteDelayBase;
}

void Raid::tick()
{
    long long ticks = mTicksInState;
    mTicksInState = ticks + 1;
    switch (mState)
    {
    case STATE_PREPARING:
        if (mTicksInState >= static_cast<long long>(mPreparationTicks))
            setState(STATE_PICKING_SPAWN_POINT);
        break;

    case STATE_PICKING_SPAWN_POINT:
    {
        bool valid = true;
        double x = mSpawnX;
        double y = mSpawnY;
        double z = mSpawnZ;
        if (!mVillage->pickRaidSpawnPoint(mSpawnFailures, x, y, z, valid))
            break;
        if (!valid)
        {
            setState(STATE_OVER);
            break;
        }
        mSpawnX = x;
        mSpawnY = y;
        mSpawnZ = z;
        setState(STATE_SPAWNING);
        break;
    }

    case STATE_SPAWNING:
        if (ticks == 0)
        {
            mVillage->spawnRaidGroup(mSpawnX, mSpawnY, mSpawnZ, mWavesDone, mRaiders);
            break;
        }
        if (ticks == 1)
            mVillage->registerRaiders(mRaiders);
        if (mRaiders.empty())
        {
            ++mSpawnFailures;
            setState(mSpawnFailures > mMaxSpawnFailures ? STATE_OVER : STATE_PICKING_SPAWN_POINT);
        }
        else
        {
            mWaveSize = static_cast<unsigned char>(mRaiders.size());
            mSpawnFailures = 0;
            mVillage->playRaidHorn(mSpawnX, mSpawnY, mSpawnZ);
            setState(STATE_WAVE_IN_PROGRESS);
        }
        break;

    case STATE_WAVE_IN_PROGRESS:
    {
        size_t i = 0;
        while (i < mRaiders.size())
        {
            if (mVillage->isRaiderInVillage(mRaiders[i]))
            {
                ++i;
                continue;
            }
            mRaiders.erase(mRaiders.begin() + i);
            mLocationUpdateInterval = mLocationUpdateIntervalBase;
        }
        if (mRaiders.empty())
        {
            int delay = mGroupCompleteDelay--;
            if (delay < 1)
            {
                ++mWavesDone;
                setState(mWavesDone < mNumWaves ? STATE_PREPARING : STATE_VICTORY);
            }
        }
        else
        {
            int interval = mLocationUpdateInterval--;
            if (interval < 2)
            {
                mLocationUpdateInterval = mLocationUpdateIntervalBase;
                mVillage->updateRaidLocation(mRaiders);
            }
        }
        break;
    }

    case STATE_VICTORY:
        mVillage->onRaidVictory();
        setState(STATE_OVER);
        break;

    default:
        break;
    }
}

int Raid::getState()
{
    return mState;
}

long long Raid::getTicksInState()
{
    return mTicksInState;
}

float Raid::getProgress()
{
    switch (mState)
    {
    case STATE_PREPARING:
        if (mPreparationTicks <= 0)
            return 0.0f;
        return Mth::clamp(static_cast<float>(mTicksInState) / static_cast<float>(mPreparationTicks), 0.0f, 1.0f);
    case STATE_PICKING_SPAWN_POINT:
    case STATE_SPAWNING:
        return 1.0f;
    case STATE_WAVE_IN_PROGRESS:
        if (mWaveSize == 0)
            return 0.0f;
        return Mth::clamp(static_cast<float>(mRaiders.size()) / static_cast<float>(mWaveSize), 0.0f, 1.0f);
    default:
        return 0.0f;
    }
}

int Raid::getRaiderCount()
{
    return static_cast<int>(mRaiders.size());
}

const std::vector<std::wstring>& Raid::getRaiders()
{
    return mRaiders;
}

void Raid::addRaider(std::vector<std::wstring>& raiders, const std::wstring& id)
{
    for (size_t i = 0; i < raiders.size(); ++i)
    {
        if (raiders[i] == id)
            return;
    }
    raiders.push_back(id);
}

void Raid::save(CompoundTag* tag)
{
    tag->putInt(L"State", mState);
    tag->putByte(L"GroupNum", mWavesDone);
    tag->putByte(L"NumGroups", mNumWaves);
    tag->putLong(L"Ticks", mTicksInState);
    tag->putFloat(L"SpawnX", static_cast<float>(mSpawnX));
    tag->putFloat(L"SpawnY", static_cast<float>(mSpawnY));
    tag->putFloat(L"SpawnZ", static_cast<float>(mSpawnZ));
    ListTag* raiders = new ListTag();
    for (size_t i = 0; i < mRaiders.size(); ++i)
        raiders->add(new StringTag(mRaiders[i]));
    tag->put(L"Raiders", raiders);
    tag->putByte(L"NumRaiders", mWaveSize);
    tag->putByte(L"SpawnFails", mSpawnFailures);
}

void Raid::load(CompoundTag* tag)
{
    mState = tag->getInt(L"State");
    mWavesDone = tag->getByte(L"GroupNum");
    mNumWaves = tag->getByte(L"NumGroups");
    mTicksInState = tag->getLong(L"Ticks");
    mSpawnX = tag->getFloat(L"SpawnX");
    mSpawnY = tag->getFloat(L"SpawnY");
    mSpawnZ = tag->getFloat(L"SpawnZ");
    mRaiders.clear();
    ListTag* raiders = tag->getList(L"Raiders", Tag::TAG_STRING);
    for (int i = 0; i < raiders->size(); ++i)
        addRaider(mRaiders, raiders->getString(i));
    mWaveSize = tag->getByte(L"NumRaiders");
    mSpawnFailures = tag->getByte(L"SpawnFails");
}

void Raid::spawnGroup(ServerLevel* level, int wave, double x, double y, double z, bool randomize,
                      std::vector<std::wstring>& spawned)
{
    if (wave < 0 || wave >= RAID_GROUP_COUNT)
        return;
    Random* random = level->mRandom;
    const RaidGroup& group = RAID_GROUPS[wave];
    BlockPos spawnPos(Mth::floor(x), Mth::floor(y), Mth::floor(z));
    for (int entryIndex = 0; entryIndex < group.mCount; ++entryIndex)
    {
        const RaidGroupEntry& entry = group.mEntries[entryIndex];
        if (!NaturalMobSpawner::isSpawnPositionOk(MobSpawnPlacements::getPlacementType(entry.mType), level, spawnPos, 0,
                                                  0))
            continue;

        std::vector<boost::shared_ptr<Mob> > mobs;
        for (int member = 0; member < entry.mCount; ++member)
        {
            double mobX = x;
            double mobY = y + 1.0;
            double mobZ = z;
            if (randomize)
                findSpawnPos(level, random, mobX, mobY, mobZ, 4, 4, 10);

            boost::shared_ptr<Mob> mob = boost::dynamic_pointer_cast<Mob>(EntityIO::newEntity(entry.mType, level));
            if (mob == NULL)
                continue;
            mob->moveTo(mobX, mobY, mobZ, random->nextFloat() * 360.0f, 0.0f);
            if (!mob->checkSpawnObstruction())
            {
                mob->remove();
                continue;
            }
            mob->checkDespawn();
            if (!mob->mRemoved)
            {
                mob->setDespawnProtected();
                mob->finalizeMobSpawn(level->getCurrentDifficultyAt(BlockPos(mob)), NULL, L"");
                if (mob->checkSpawnObstruction())
                {
                    mob->setPersistenceRequired(true);
                    level->addEntity(mob);
                }
                else
                {
                    mob->remove();
                }
            }
            mobs.push_back(mob);
            addRaider(spawned, mob->getUUID());
        }

        for (size_t i = 0; i < mobs.size(); ++i)
        {
            mobs[i]->fireEvent(entry.mEvent);
            mobs[i]->setDespawnProtected();
        }
    }
}

bool Raid::findSpawnPos(Level* level, Random* random, double& x, double& y, double& z, int horizontalRange,
                        int verticalRange, int tries)
{
    for (int attempt = 0; attempt < tries; ++attempt)
    {
        int offsetZ = random->nextInt(horizontalRange * 2) - horizontalRange;
        int offsetY = random->nextInt(verticalRange * 2) - verticalRange;
        int offsetX = random->nextInt(horizontalRange * 2) - horizontalRange;
        double tryX = Mth::floor(x) + static_cast<double>(offsetX);
        double tryY = Mth::floor(y) + static_cast<double>(offsetY);
        double tryZ = Mth::floor(z) + static_cast<double>(offsetZ);
        if (findStandingY(level, tryX, tryY, tryZ, verticalRange))
        {
            x = tryX;
            y = tryY;
            z = tryZ;
            return true;
        }
    }
    return false;
}
