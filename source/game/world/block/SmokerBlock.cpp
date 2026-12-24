#include "game/world/block/SmokerBlock.hpp"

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
#include "game/world/block/SmokerBlockEntity.hpp"
#include "game/world/generation/Player.hpp"

SmokerBlock::SmokerBlock(bool lit) : FurnaceBlock(lit)
{
    registerDefaultState(mStateDefinition->any());
    mCrackleSound = SoundEvents::SMOKER_SMOKE;
}

boost::shared_ptr<BlockEntity> SmokerBlock::newBlockEntity(Level* level, int)
{
    boost::shared_ptr<BlockEntity> blockEntity = boost::shared_ptr<SmokerBlockEntity>(new SmokerBlockEntity());
    blockEntity->setLevel(level);
    return blockEntity;
}

Item* SmokerBlock::getResource(const BlockState*, Random*, int)
{
    return Item::byBlock(Blocks::smoker);
}

bool SmokerBlock::use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                       InteractionHand::EInteractionHand, const Direction*, float, float, float, bool clientSide)
{
    if (clientSide)
        return false;
    if (!level->mIsClientSide)
    {
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
        if (blockEntity->GetType() == BlockEntityType::SMOKER)
            player->openContainer(boost::static_pointer_cast<FurnaceBlockEntity>(blockEntity));
    }
    return true;
}

void SmokerBlock::setPlacedBy(Level* level, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<LivingEntity> placer, not_null_ptr<ItemInstance> itemInstance)
{
    level->setBlock(pos, state->setValue(FACING, placer->getDirection()->getOpposite()), Block::UPDATE_CLIENTS, false);
    if (itemInstance->hasCustomHoverName())
    {
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
        if (blockEntity->GetType() == BlockEntityType::SMOKER)
        {
            boost::shared_ptr<FurnaceBlockEntity> furnace = boost::static_pointer_cast<FurnaceBlockEntity>(blockEntity);
            furnace->setCustomName(itemInstance->getHoverNameUnfiltered(), itemInstance->getOwnerUUID(),
                                   itemInstance->wasCreatedByRestrictedPlayer(), itemInstance->wasCreatedOnHost());
        }
    }
}

void SmokerBlock::onRemove(Level* level, const BlockPos& pos, const BlockState* state)
{
    if (!sKeepInventory)
    {
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
        if (blockEntity != NULL && blockEntity->GetType() == BlockEntityType::SMOKER)
        {
            Containers::dropContents(level, pos, boost::static_pointer_cast<FurnaceBlockEntity>(blockEntity));
            level->updateNeighbourForOutputSignal(pos, this);
        }
    }
    BaseEntityBlock::onRemove(level, pos, state);
}

not_null_ptr<ItemInstance> SmokerBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::smoker)));
}

not_null_ptr<ItemInstance> SmokerBlock::getSilkTouchItemInstance(const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::smoker)));
}

EPistonPushReaction SmokerBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

void SmokerBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"smoker_side");
    mFrontIcon = iconRegister->registerIcon(mLit ? L"smoker_front_on" : L"smoker_front");
    mTopIcon = iconRegister->registerIcon(L"smoker_top");
}
