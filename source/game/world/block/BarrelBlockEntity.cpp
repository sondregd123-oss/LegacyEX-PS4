#include "game/world/block/BarrelBlockEntity.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/core/EntityType.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BarrelBlock.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

BarrelBlockEntity::BarrelBlockEntity() : ChestBlockEntity()
{
}

BlockEntity* BarrelBlockEntity::create()
{
    return new BarrelBlockEntity();
}

void BarrelBlockEntity::startOpen(boost::shared_ptr<Player> player)
{
    int previousCount = mOpenCount;
    ChestBlockEntity::startOpen(player);
    if (previousCount < 1 && mOpenCount > 0)
        setOpen(true, player->mLevel, getBlockPos());
}

void BarrelBlockEntity::stopOpen(boost::shared_ptr<Player> player)
{
    int previousCount = mOpenCount;
    ChestBlockEntity::stopOpen(player);
    if (previousCount > 0 && mOpenCount == 0)
        setOpen(false, player->mLevel, getBlockPos());
}

int BarrelBlockEntity::getTypeId(bool)
{
    return ClientboundContainerOpenPacket::BARREL;
}

void BarrelBlockEntity::playOpenSound(Level* level)
{
    BlockPos pos = getBlockPos();
    level->playSound(boost::shared_ptr<Player>(), pos.x + 0.5, pos.y + 0.5, pos.z + 0.5, SoundEvents::BARREL_OPEN,
                     SoundSource::eSoundSource_Blocks, 0.2f, level->mRandom->nextFloat() * 0.1f + 0.9f, 16.0f);
}

void BarrelBlockEntity::playCloseSound(Level* level)
{
    BlockPos pos = getBlockPos();
    level->playSound(boost::shared_ptr<Player>(), pos.x + 0.5, pos.y + 0.5, pos.z + 0.5, SoundEvents::BARREL_CLOSE,
                     SoundSource::eSoundSource_Blocks, 0.2f, level->mRandom->nextFloat() * 0.1f + 0.9f, 16.0f);
}

uint64_t BarrelBlockEntity::GetType()
{
    return BlockEntityType::BARREL;
}

void BarrelBlockEntity::setOpen(bool open, Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (state->getBlock() != Blocks::barrel || blockEntity == NULL
        || blockEntity->GetType() != BlockEntityType::BARREL)
        return;
    const BlockState* newState = Blocks::barrel->defaultBlockState()
                                     ->setValue(BarrelBlock::FACING, state->getValue(BarrelBlock::FACING))
                                     ->setValue<bool>(BarrelBlock::OPEN, open);
    level->setBlock(pos, newState, Block::UPDATE_ALL, false);
}
