#include "game/item/SignItem.hpp"
#include "game/core/EntityType.hpp"

#include "game/core/Direction.hpp"
#include "game/core/GenericStats.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Stats.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockEntity.hpp"
#include "game/world/block/BlockItem.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/AbstractProperty.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/SignBlockEntity.hpp"
#include "game/world/block/StandingSignBlock.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/block/WallSignBlock.hpp"
#include "game/world/generation/Player.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

SignItem::SignItem()
{
    mMaxStackSize = 16;
#ifdef MINECRAFT_PC
    mWoodType = 0;
#endif
}

#ifdef MINECRAFT_PC
SignItem::SignItem(int woodType)
{
    mMaxStackSize = 16;
    mWoodType = woodType;
    mSignBlocks[0] = std::make_pair(Blocks::standing_sign, Blocks::wall_sign);
    mSignBlocks[1] = std::make_pair(Blocks::standing_sign_spruce, Blocks::wall_sign_spruce);
    mSignBlocks[2] = std::make_pair(Blocks::standing_sign_birch, Blocks::wall_sign_birch);
    mSignBlocks[3] = std::make_pair(Blocks::standing_sign_jungle, Blocks::wall_sign_jungle);
    mSignBlocks[4] = std::make_pair(Blocks::standing_sign_acacia, Blocks::wall_sign_acacia);
    mSignBlocks[5] = std::make_pair(Blocks::standing_sign_dark_oak, Blocks::wall_sign_dark_oak);
}
#endif

InteractionResult::EInteractionResult SignItem::useOn(boost::shared_ptr<Player> player, Level* level,
                                                      const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                      const Direction* direction, float hitX, float hitY, float hitZ,
                                                      bool simulate)
{
    BlockPos signPos = pos;
    const BlockState* state = level->getBlockState(signPos);
    bool replaceable = state->getBlock()->mayReplaceWithPlace(level, signPos);

    if (direction == Direction::DOWN)
    {
        return InteractionResult::eInteractionResult_Fail;
    }

    if (!state->getMaterial()->isSolid() && !replaceable)
    {
        return InteractionResult::eInteractionResult_Fail;
    }

    if (replaceable && direction != Direction::UP)
    {
        return InteractionResult::eInteractionResult_Fail;
    }

    signPos = pos.relative(direction);

    not_null_ptr<ItemInstance> itemInstance = player->getItemInHand(hand);

    if (!player->mayUseItemAt(signPos, direction, itemInstance) || !Blocks::standing_sign->mayPlace(level, signPos))
    {
        return InteractionResult::eInteractionResult_Fail;
    }

    if (level->mIsClientSide)
    {
        return InteractionResult::eInteractionResult_Success;
    }

    if (!simulate)
    {
        if (replaceable)
        {
            signPos = signPos.below();
        }

        Block* standingSign = Blocks::standing_sign;
        Block* wallSign = Blocks::wall_sign;
#ifdef MINECRAFT_PC
        if (PcUpdate114Enabled())
        {
            standingSign = mSignBlocks.at(mWoodType).first;
            wallSign = mSignBlocks.at(mWoodType).second;
        }
#endif
        if (direction == Direction::UP)
        {
            int rotation = Mth::absFloor((double)((player->mYRot + 180.0f) * 16.0f / 360.0f) + 0.5) & 15;
            level->setBlock(signPos,
                            standingSign->defaultBlockState()->setValue(StandingSignBlock::ROTATION, rotation),
                            Block::UPDATE_ALL | Block::UPDATE_IMMEDIATE, false);
        }
        else
        {
            level->setBlock(signPos, wallSign->defaultBlockState()->setValue(WallSignBlock::FACING, direction),
                            Block::UPDATE_ALL | Block::UPDATE_IMMEDIATE, false);
        }

        itemInstance->shrink(1);

        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(signPos);

        if (blockEntity && eTYPE_DERIVED_FROM(BlockEntityType::SIGN, blockEntity->GetType()))
        {
#ifdef MINECRAFT_PC
            boost::static_pointer_cast<SignBlockEntity>(blockEntity)->mWoodType = mWoodType;
#endif
            if (BlockItem::updateCustomBlockEntityTag(level, player, signPos, itemInstance))
            {
                player->openTextEdit(boost::dynamic_pointer_cast<SignBlockEntity>(blockEntity));
            }
        }

        Block* signBlock = direction == Direction::UP ? Blocks::standing_sign : Blocks::wall_sign;

        player->awardStat(GenericStats::blocksPlaced(signBlock),
                          GenericStats::param_blocksPlaced(signBlock->getBlockState(itemInstance->getAuxValue()), 1));
    }

    return InteractionResult::eInteractionResult_Success;
}
