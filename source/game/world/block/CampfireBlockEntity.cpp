#include "game/world/block/CampfireBlockEntity.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/GameRules.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/item/FurnaceRecipes.hpp"
#include "game/network/ClientboundBlockEntityDataPacket.hpp"
#include "game/server/MinecraftServer.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/CampfireBlock.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/DimensionType.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/PlayerList.hpp"

static const wchar_t* const ITEM_KEYS[CampfireBlockEntity::SLOTS] = {L"Item1", L"Item2", L"Item3", L"Item4"};

CampfireBlockEntity::CampfireBlockEntity() : BlockEntity()
{
    for (int i = 0; i < SLOTS; i++)
    {
        mItems[i] = ItemInstance::EMPTY;
        mCookingTime[i] = 0;
    }
    mWasLit = false;
    mSmokeInterval = 7;
}

BlockEntity* CampfireBlockEntity::create()
{
    return new CampfireBlockEntity();
}

boost::shared_ptr<BlockEntity> CampfireBlockEntity::clone()
{
    boost::shared_ptr<CampfireBlockEntity> result(new CampfireBlockEntity());
    BlockEntity::clone(result);
    CompoundTag* tag = save(new CompoundTag());
    result->load(tag);
    delete tag;
    return result;
}

void CampfireBlockEntity::tick()
{
    if (mLevel == NULL)
        return;
    const BlockState* state = mLevel->getBlockState(mPos);
    if (dynamic_cast<CampfireBlock*>(state->getBlock()) == NULL)
        return;
    const Direction* facing = state->getValue(CampfireBlock::FACING);
    Random* random = mLevel->mRandom;

    if (state->getValue(CampfireBlock::EXTINGUISHED))
    {
        if (mWasLit)
        {
            mWasLit = false;
            for (int i = 0; i < SLOTS; i++)
                mCookingTime[i] = 0;
            for (int i = 0; i < 16; i++)
            {
                float x = (float)mPos.x + random->nextFloat();
                float y = (float)mPos.y + random->nextFloat(0.3f);
                float z = (float)mPos.z + random->nextFloat();
                mLevel->addParticle(PARTICLE_SMOKE, x, y, z, 0.0, 0.0, 0.0, arrayWithLength<int>());
            }
        }
        BlockEntity::tick();
        return;
    }

    mWasLit = true;
    for (int slot = 0; slot < SLOTS; slot++)
    {
        if (mItems[slot]->isEmpty())
            continue;
        int time = mCookingTime[slot];
        if (time % 6 == 0)
        {
            const Direction* side = Direction::from2DDataValue(((facing->get2DDataValue() + slot) % 4 + 4) % 4);
            const Direction* across = side->getClockWise();
            float x = (float)mPos.x + 0.5f - (float)side->getStepX() * 0.3125f + (float)across->getStepX() * 0.3125f;
            float y = (float)mPos.y + 0.5f;
            float z = (float)mPos.z + 0.5f - (float)side->getStepZ() * 0.3125f + (float)across->getStepZ() * 0.3125f;
            for (int i = 0; i < 4; i++)
                mLevel->addParticle(PARTICLE_SMOKE, x, y, z, 0.0, 0.0, 0.0, arrayWithLength<int>());
        }
        mCookingTime[slot] = time + 1;
        if (time >= COOK_TIME - 1)
            cook(mLevel, slot);
    }

    if (random->nextInt(50) == 0)
    {
        mLevel->playSound(boost::shared_ptr<Player>(), mPos.x + 0.5, mPos.y + 0.2, mPos.z + 0.5,
                          SoundEvents::CAMPFIRE_CRACKLE, SoundSource::eSoundSource_Blocks, 1.0f, 1.0f, 16.0f);
    }

    if (mLevel->getGameTime() % mSmokeInterval == 0)
    {
        mSmokeInterval = random->nextInt(7, 16);
        float dx = random->nextFloat(-0.25f, 0.25f);
        float dz = random->nextFloat(-0.25f, 0.25f);
        float y = (float)mPos.y + 0.5f;
        if (mLevel->getBlockState(mPos.above())->getMaterial() != Material::AIR)
        {
            Material* twoAbove = mLevel->getBlockState(mPos.above(2))->getMaterial();
            if (twoAbove == Material::AIR || twoAbove->isLiquid())
            {
                BlockEntity::tick();
                return;
            }
            y += 1.0f;
        }
        float x = 0.5f + (float)mPos.x + dx;
        float z = 0.5f + (float)mPos.z + dz;
        const ParticleType* type = mLevel->getBlock(mPos.below()) == Blocks::hay_block
                                       ? PARTICLE_CAMPFIRE_SIGNAL_SMOKE
                                       : PARTICLE_CAMPFIRE_COSY_SMOKE;
        mLevel->addParticle(type, x, y, z, 0.0, 0.07, 0.0, arrayWithLength<int>());
    }
    BlockEntity::tick();
}

void CampfireBlockEntity::load(CompoundTag* tag)
{
    BlockEntity::load(tag);
    arrayWithLength<int> times = tag->getIntArray(L"CookingTimes");
    for (int i = 0; i < SLOTS; i++)
        mCookingTime[i] = i < (int)times.length ? times[i] : 0;
    for (int i = 0; i < SLOTS; i++)
    {
        CompoundTag* item = tag->getCompound(ITEM_KEYS[i]);
        if (item == NULL || item->isEmpty())
            mItems[i] = ItemInstance::EMPTY;
        else
            mItems[i] = not_null_ptr<ItemInstance>(new ItemInstance(item));
    }
}

CompoundTag* CampfireBlockEntity::save(CompoundTag* tag)
{
    BlockEntity::save(tag);
    arrayWithLength<int> times(SLOTS, true);
    for (int i = 0; i < SLOTS; i++)
        times[i] = mCookingTime[i];
    tag->putIntArray(L"CookingTimes", times);
    for (int i = 0; i < SLOTS; i++)
    {
        if (!mItems[i]->isEmpty())
            tag->put(ITEM_KEYS[i], mItems[i]->save(new CompoundTag()));
    }
    return tag;
}

void CampfireBlockEntity::setChanged()
{
    if (mLevel != NULL && !mLevel->mIsClientSide)
    {
        mLevel->setBlock(mPos, mLevel->getBlockState(mPos), 11, false);
        if (gMinecraftServer != NULL)
            gMinecraftServer->getPlayers()->broadcastAll(getUpdatePacket());
    }
    BlockEntity::setChanged();
}

boost::shared_ptr<Packet> CampfireBlockEntity::getUpdatePacket()
{
    return boost::shared_ptr<ClientboundBlockEntityDataPacket>(
        new ClientboundBlockEntityDataPacket(mPos, 17, mLevel->mDimension->getType()->getId(), getUpdateTag()));
}

CompoundTag* CampfireBlockEntity::getUpdateTag()
{
    return save(new CompoundTag());
}

uint64_t CampfireBlockEntity::GetType()
{
    return BlockEntityType::CAMPFIRE;
}

not_null_ptr<ItemInstance> CampfireBlockEntity::getItem(int slot)
{
    if (slot >= SLOTS)
        return ItemInstance::EMPTY;
    return mItems[slot];
}

bool CampfireBlockEntity::hasEmptySlot()
{
    for (int i = 0; i < SLOTS; i++)
    {
        if (mItems[i]->isEmpty())
            return true;
    }
    return false;
}

bool CampfireBlockEntity::placeFood(not_null_ptr<ItemInstance> item)
{
    for (int i = 0; i < SLOTS; i++)
    {
        if (mItems[i]->isEmpty())
        {
            item->setCount(1);
            mItems[i] = item;
            mCookingTime[i] = 0;
            setChanged();
            return true;
        }
    }
    return false;
}

void CampfireBlockEntity::removeItem(int slot)
{
    mItems[slot] = ItemInstance::EMPTY;
    setChanged();
}

void CampfireBlockEntity::dropContents(Level* level)
{
    for (int i = 0; i < SLOTS; i++)
    {
        if (mItems[i]->isEmpty() || mItems[i]->getCount() <= 0)
            continue;
        if (!level->mIsClientSide && level->getGameRules()->getBoolean(GameRules::RULE_DOBLOCKDROPS))
            Block::popResource(level, mPos, mItems[i]);
        removeItem(i);
    }
}

void CampfireBlockEntity::cook(Level* level, int slot)
{
    if (level->mIsClientSide || !level->getGameRules()->getBoolean(GameRules::RULE_DOBLOCKDROPS))
        return;
    ItemInstance* result =
        FurnaceRecipes::getInstance()->getResult(mItems[slot], FurnaceRecipes::COOKER_CAMPFIRE);
    Block::popResource(level, mPos, result->copy());
    removeItem(slot);
}
