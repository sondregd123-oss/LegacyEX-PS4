#include "game/world/block/BellBlockEntity.hpp"

#include <typeinfo>
#include <vector>

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/network/ClientboundBlockEntityDataPacket.hpp"
#include "game/util/AABB.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BellBlock.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/DimensionType.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/RaidComponent.hpp"

BellBlockEntity::BellBlockEntity() : BlockEntity()
{
    mTicks = 0;
    mShaking = false;
    mClickDirection = Direction::NORTH;
    mXRot = 0.0f;
    mZRot = 0.0f;
    mPowered = false;
    mVillagerCooldown = 0;
}

BlockEntity* BellBlockEntity::create()
{
    return new BellBlockEntity();
}

boost::shared_ptr<BlockEntity> BellBlockEntity::clone()
{
    boost::shared_ptr<BellBlockEntity> result(new BellBlockEntity());
    BlockEntity::clone(result);
    CompoundTag* tag = save(new CompoundTag());
    result->load(tag);
    delete tag;
    return result;
}

void BellBlockEntity::tick()
{
    mTicks++;
    if (mShaking)
        mTicks++;
    if (mTicks >= RING_TICKS)
    {
        mShaking = false;
        mTicks = 0;
    }
    if (mVillagerCooldown > 0)
        mVillagerCooldown--;

    if (mLevel->getBestNeighborSignal(getBlockPos()) <= 0)
    {
        mPowered = false;
        return;
    }
    if (mPowered)
        return;
    mPowered = true;
    const BlockState* state = mLevel->getBlockState(getBlockPos());
    ring(state->getValue(BellBlock::FACING), mLevel, true);
    setChanged();
    mLevel->updateNeighborsAt(getBlockPos(), getBlock(), true);
}

void BellBlockEntity::load(CompoundTag* tag)
{
    BlockEntity::load(tag);
    mShaking = tag->getBoolean(L"Ringing");
    mTicks = tag->getInt(L"Ticks");
    mClickDirection = Direction::from3DDataValue(tag->getInt(L"Direction"));
    mXRot = tag->getFloat(L"xRot");
    mZRot = tag->getFloat(L"zRot");
}

CompoundTag* BellBlockEntity::save(CompoundTag* tag)
{
    BlockEntity::save(tag);
    tag->putBoolean(L"Ringing", mShaking);
    tag->putInt(L"Ticks", mTicks);
    tag->putInt(L"Direction", mClickDirection->get3DDataValue());
    tag->putFloat(L"xRot", mXRot);
    tag->putFloat(L"zRot", mZRot);
    return tag;
}

boost::shared_ptr<Packet> BellBlockEntity::getUpdatePacket()
{
    return boost::shared_ptr<ClientboundBlockEntityDataPacket>(
        new ClientboundBlockEntityDataPacket(mPos, 16, mLevel->mDimension->getType()->getId(), getUpdateTag()));
}

CompoundTag* BellBlockEntity::getUpdateTag()
{
    return save(new CompoundTag());
}

uint64_t BellBlockEntity::GetType()
{
    return BlockEntityType::BELL;
}

void BellBlockEntity::ring(const Direction* direction, Level* level, bool byPlayer)
{
    mTicks = 0;
    mShaking = true;
    mClickDirection = direction;
    level->playSound(boost::shared_ptr<Player>(), getBlockPos(), SoundEvents::BELL_BLOCK,
                     SoundSource::eSoundSource_Blocks, 1.0f, 1.0f, 16.0f);

    const BlockState* state = level->getBlockState(getBlockPos());
    state = state->setValue(BellBlock::FACING, state->getValue(BellBlock::FACING)->getOpposite());
    level->setBlock(getBlockPos(), state, 3, false);
    state = level->getBlockState(getBlockPos());
    state = state->setValue(BellBlock::FACING, state->getValue(BellBlock::FACING)->getOpposite());
    level->setBlock(getBlockPos(), state, 3, false);

    if (byPlayer && mVillagerCooldown <= 0 && !level->mIsClientSide)
    {
        AABB* box = AABB::newTemp(getBlockPos())->grow(32.0, 12.0, 32.0);
        std::vector<boost::shared_ptr<Entity> >* mobs = level->getEntitiesOfClass(typeid(Mob), box);
        if (mobs != NULL)
        {
            for (std::vector<boost::shared_ptr<Entity> >::iterator it = mobs->begin(); it != mobs->end(); ++it)
            {
                RaidComponent* raid = static_cast<Mob*>(it->get())->getRaidComponent();
                if (raid != NULL)
                    raid->mReactToBell = true;
            }
            delete mobs;
        }
        mVillagerCooldown = VILLAGER_COOLDOWN;
    }
}
