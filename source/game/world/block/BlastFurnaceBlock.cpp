#include "game/world/block/BlastFurnaceBlock.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/IconRegister.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/Containers.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/BlastFurnaceBlockEntity.hpp"
#include "game/world/generation/Player.hpp"

BlastFurnaceBlock::BlastFurnaceBlock(bool lit) : FurnaceBlock(lit)
{
    registerDefaultState(mStateDefinition->any());
    mCrackleSound = SoundEvents::BLASTFURNACE_FIRE_CRACKLE;
}

boost::shared_ptr<BlockEntity> BlastFurnaceBlock::newBlockEntity(Level* level, int)
{
    boost::shared_ptr<BlockEntity> blockEntity = boost::shared_ptr<BlastFurnaceBlockEntity>(new BlastFurnaceBlockEntity());
    blockEntity->setLevel(level);
    return blockEntity;
}

Item* BlastFurnaceBlock::getResource(const BlockState*, Random*, int)
{
    return Item::byBlock(Blocks::blast_furnace);
}

bool BlastFurnaceBlock::use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                       InteractionHand::EInteractionHand, const Direction*, float, float, float, bool clientSide)
{
    if (clientSide)
        return false;
    if (!level->mIsClientSide)
    {
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
        if (blockEntity->GetType() == BlockEntityType::BLAST_FURNACE)
            player->openContainer(boost::static_pointer_cast<FurnaceBlockEntity>(blockEntity));
    }
    return true;
}

void BlastFurnaceBlock::setPlacedBy(Level* level, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<LivingEntity> placer, not_null_ptr<ItemInstance> itemInstance)
{
    level->setBlock(pos, state->setValue(FACING, placer->getDirection()->getOpposite()), Block::UPDATE_CLIENTS, false);
    if (itemInstance->hasCustomHoverName())
    {
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
        if (blockEntity->GetType() == BlockEntityType::BLAST_FURNACE)
        {
            boost::shared_ptr<FurnaceBlockEntity> furnace = boost::static_pointer_cast<FurnaceBlockEntity>(blockEntity);
            furnace->setCustomName(itemInstance->getHoverNameUnfiltered(), itemInstance->getOwnerUUID(),
                                   itemInstance->wasCreatedByRestrictedPlayer(), itemInstance->wasCreatedOnHost());
        }
    }
}

void BlastFurnaceBlock::onRemove(Level* level, const BlockPos& pos, const BlockState* state)
{
    if (!sKeepInventory)
    {
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
        if (blockEntity != NULL && blockEntity->GetType() == BlockEntityType::BLAST_FURNACE)
        {
            Containers::dropContents(level, pos, boost::static_pointer_cast<FurnaceBlockEntity>(blockEntity));
            level->updateNeighbourForOutputSignal(pos, this);
        }
    }
    BaseEntityBlock::onRemove(level, pos, state);
}

not_null_ptr<ItemInstance> BlastFurnaceBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::blast_furnace)));
}

not_null_ptr<ItemInstance> BlastFurnaceBlock::getSilkTouchItemInstance(const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::blast_furnace)));
}

EPistonPushReaction BlastFurnaceBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

void BlastFurnaceBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"blast_furnace_side");
    mFrontIcon = iconRegister->registerIcon(mLit ? L"blast_furnace_front_on" : L"blast_furnace_front");
    mTopIcon = iconRegister->registerIcon(L"blast_furnace_top");
}
