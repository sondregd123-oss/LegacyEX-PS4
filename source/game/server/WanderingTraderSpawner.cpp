#include "game/server/WanderingTraderSpawner.hpp"

#include <cmath>
#include <vector>

#include "game/core/DifficultyInstance.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/Mth.hpp"
#include "game/core/WanderingTrader.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/util/Random.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/DimensionType.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/VillageManager.hpp"

static const float SPAWN_CHANCES[] = {0.0f, 0.25f, 0.5f, 0.75f};
static const int SPAWN_CHANCE_COUNT = 4;

WanderingTraderSpawner::WanderingTraderSpawner(ServerLevel* level)
    : mLevel(level),
      mNextCheck(0),
      mSpawning(false),
      mFailedRolls(0)
{
}

static bool isOverworld(Level* level)
{
    return level->mDimension->getType()->getId() == 0;
}

void WanderingTraderSpawner::tick()
{
    if (mLevel == NULL || mLevel->mIsClientSide)
        return;
    if (!mLevel->getGameRules()->getBoolean(GameRules::RULE_DOMOBSPAWNING))
        return;

    if (!mSpawning)
    {
        if (mLevel->getGameTime() >= mNextCheck)
        {
            mNextCheck = mLevel->getGameTime() + 24000;
            float roll = mLevel->mRandom->nextFloat();
            int index = mFailedRolls < SPAWN_CHANCE_COUNT - 1 ? mFailedRolls : SPAWN_CHANCE_COUNT - 1;
            if (roll < SPAWN_CHANCES[index])
            {
                mFailedRolls = 0;
                mSpawning = true;
            }
            else
            {
                ++mFailedRolls;
            }
        }
        if (!mSpawning)
            return;
    }

    boost::shared_ptr<Player> player = pickPlayer();
    if (player == NULL)
        return;
    if (getTrader() != NULL && !isTraderAlone())
        return;

    BlockPos pos = findSpawnPos(BlockPos(player));
    if (pos == BlockPos::ZERO && mLevel->mRandom->nextFloat() < 0.0001f)
        pos = findFallbackPos(BlockPos(player));
    if (pos == BlockPos::ZERO || !isOverworld(mLevel) || !mLevel->hasChunkAt(pos))
        return;

    boost::shared_ptr<WanderingTrader> oldTrader = getTrader();
    if (oldTrader != NULL)
        oldTrader->setDespawnFlag();
    trySpawn(pos);
}

boost::shared_ptr<Player> WanderingTraderSpawner::pickPlayer()
{
    std::vector<boost::shared_ptr<Player> > players;
    for (std::vector<boost::shared_ptr<Player> >::iterator it = mLevel->mPlayers.begin(); it != mLevel->mPlayers.end();
         ++it)
    {
        if ((*it)->mDimension == 0)
            players.push_back(*it);
    }
    if (players.empty())
        return boost::shared_ptr<Player>();
    if (players.size() == 1)
        return players[0];
    return players[mLevel->mRandom->nextInt(static_cast<int>(players.size()))];
}

boost::shared_ptr<WanderingTrader> WanderingTraderSpawner::getTrader()
{
    if (mTraderUuid.empty())
        return boost::shared_ptr<WanderingTrader>();
    return boost::dynamic_pointer_cast<WanderingTrader>(mLevel->getEntityByUUID(mTraderUuid));
}

bool WanderingTraderSpawner::isTraderAlone()
{
    boost::shared_ptr<WanderingTrader> trader = getTrader();
    BlockPos traderPos(trader);
    for (std::vector<boost::shared_ptr<Player> >::iterator it = mLevel->mPlayers.begin(); it != mLevel->mPlayers.end();
         ++it)
    {
        if ((*it)->mDimension != 0)
            continue;
        return (*it)->distanceToSqr(traderPos) > 576.0;
    }
    return true;
}

BlockPos WanderingTraderSpawner::findSpawnPos(const BlockPos& playerPos)
{
    VillageManager* villages = mLevel->getVillageManager();
    if (villages == NULL)
        return BlockPos::ZERO;
    boost::shared_ptr<VillageDwelling> village = villages->getClosestVillage(playerPos, 24);
    if (village == NULL)
        return BlockPos::ZERO;
    boost::shared_ptr<POIInstance> meetingPoint = village->getClosestClaimedPOI(POIInstance::TYPE_MEETING, playerPos);
    if (meetingPoint == NULL)
        return BlockPos::ZERO;

    const BlockPos& centre = meetingPoint->mPos;
    Random* random = mLevel->mRandom;
    int distance = random->nextInt(2) + 1;
    float angle = random->nextFloat() * 360.0f;
    int x = static_cast<int>(floorf(std::cos(angle) * distance)) + centre.getX();
    int z = static_cast<int>(floorf(std::sin(angle) * distance)) + centre.getZ();
    return findStandingPos(BlockPos(x, 0, z));
}

BlockPos WanderingTraderSpawner::findFallbackPos(const BlockPos& playerPos)
{
    Random* random = mLevel->mRandom;
    for (int i = 0; i < 10; ++i)
    {
        float angle = random->nextFloat() * 360.0f;
        int x = static_cast<int>(floorf(std::cos(angle) * 24.0f)) + playerPos.getX();
        int z = static_cast<int>(floorf(std::sin(angle) * 24.0f)) + playerPos.getZ();
        int top = mLevel->mDimension->isHasCeiling() ? 128 : 256;
        BlockPos pos = findGroundBelow(BlockPos(x, top, z)).above();
        Material* material = mLevel->getBlockState(pos)->getMaterial();
        if (material == Material::WATER || material == Material::LAVA)
            continue;
        if (mLevel->getBlock(pos) == Blocks::air)
            return pos;
    }
    return BlockPos::ZERO;
}

static bool isOpen(Level* level, const BlockPos& pos)
{
    Material* material = level->getBlockState(pos)->getMaterial();
    if (material == Material::WATER || material == Material::LAVA)
        return false;
    return level->getBlock(pos) == Blocks::air;
}

BlockPos WanderingTraderSpawner::findStandingPos(const BlockPos& pos)
{
    BlockPos up = findGroundAbove(pos);
    BlockPos down = findGroundBelow(pos);
    bool upOk = up != BlockPos::ZERO && isOpen(mLevel, up.above());
    bool downOk = down != BlockPos::ZERO && isOpen(mLevel, down.above());
    if (!upOk && !downOk)
        return BlockPos::ZERO;

    up = up.above();
    down = down.above();
    if (upOk && downOk)
    {
        double upDistance = up.distSqr(pos);
        double downDistance = down.distSqr(pos);
        return downDistance > upDistance ? up : down;
    }
    return upOk ? up : down;
}

BlockPos WanderingTraderSpawner::findGroundAbove(const BlockPos& pos)
{
    int y = pos.getY() < 0 ? 0 : pos.getY();
    for (; y < 256; ++y)
    {
        if (mLevel->getBlockState(BlockPos(pos.getX(), y, pos.getZ()))->getMaterial()->isSolidBlocking())
            break;
    }
    if (y >= 256)
        return BlockPos::ZERO;
    while (mLevel->getBlock(BlockPos(pos.getX(), y, pos.getZ())) != Blocks::air)
    {
        if (y >= 256)
            return BlockPos::ZERO;
        ++y;
    }
    return BlockPos(pos.getX(), y - 1, pos.getZ());
}

BlockPos WanderingTraderSpawner::findGroundBelow(const BlockPos& pos)
{
    int y = pos.getY() > 256 ? 256 : pos.getY();
    if (mLevel->getBlock(BlockPos(pos.getX(), y, pos.getZ())) != Blocks::air)
    {
        do
        {
            if (y <= 0)
                return BlockPos::ZERO;
            --y;
        } while (mLevel->getBlock(BlockPos(pos.getX(), y, pos.getZ())) != Blocks::air);
    }
    BlockPos current(pos.getX(), y - 1, pos.getZ());
    while (current.getY() > 0)
    {
        BlockPos below = current.below();
        Material* material = mLevel->getBlockState(below)->getMaterial();
        if (material != Material::LEAVES && material->blocksMotion())
            return current;
        current = below;
    }
    return BlockPos::ZERO;
}

void WanderingTraderSpawner::trySpawn(const BlockPos& pos)
{
    boost::shared_ptr<WanderingTrader> trader(new WanderingTrader(mLevel));
    float yaw = Mth::wrapDegrees(mLevel->mRandom->nextFloat() * 360.0f);
    trader->moveTo(pos, yaw, 0.0f);
    trader->mYHeadRot = trader->mYRot;
    trader->mYBodyRot = trader->mYRot;
    trader->finalizeMobSpawn(mLevel->getCurrentDifficultyAt(pos), NULL, L"");
    if (!mLevel->addEntity(trader))
        return;
    mTraderUuid = trader->getUUID();
    mSpawning = false;
}

void WanderingTraderSpawner::load(CompoundTag* tag)
{
    if (!tag->contains(L"schedulerWT"))
        return;
    CompoundTag* schedule = tag->getCompound(L"schedulerWT");
    mNextCheck = schedule->getLong(L"nextWTSpawnCheckTick");
    mSpawning = schedule->getBoolean(L"isSpawningWT");
    mFailedRolls = schedule->getInt(L"daysSinceLastWTSpawn");
    if (schedule->contains(L"existingWT"))
        mTraderUuid = schedule->getString(L"existingWT");
}

void WanderingTraderSpawner::save(CompoundTag* tag)
{
    CompoundTag* schedule = new CompoundTag();
    schedule->putLong(L"nextWTSpawnCheckTick", mNextCheck);
    schedule->putBoolean(L"isSpawningWT", mSpawning);
    schedule->putInt(L"daysSinceLastWTSpawn", mFailedRolls);
    if (!mTraderUuid.empty() && mLevel->getEntityByUUID(mTraderUuid) != NULL)
        schedule->putString(L"existingWT", mTraderUuid);
    tag->put(L"schedulerWT", schedule);
}
