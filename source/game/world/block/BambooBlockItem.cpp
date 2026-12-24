#include "game/world/block/BambooBlockItem.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/core/Direction.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/generation/Player.hpp"

BambooBlockItem::BambooBlockItem(Block* block) : BlockItem(block)
{
    setMaxDamage(0);
    setStackedByData(false);
}

InteractionResult::EInteractionResult BambooBlockItem::useOn(boost::shared_ptr<Player> player, Level* level,
                                                             const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                             const Direction* direction, float hitX, float hitY,
                                                             float hitZ, bool simulate)
{
    not_null_ptr<ItemInstance> itemInstance = player->getItemInHand(hand);
    if (itemInstance->isEmpty())
        return InteractionResult::eInteractionResult_Fail;
    if (pos.y < 0 || pos.y >= level->getMaxBuildHeight())
        return InteractionResult::eInteractionResult_Fail;
    BlockPos besidePos = pos.relative(direction);

    if (direction == Direction::UP && !level->isEmptyBlock(pos) && level->getBlock(pos) == Blocks::bamboo)
    {
        if (level->mIsClientSide)
            return InteractionResult::eInteractionResult_Success;
        if (BlockItem::useOn(player, level, pos, hand, Direction::UP, hitX, hitY, hitZ, simulate)
            != InteractionResult::eInteractionResult_Success)
            return InteractionResult::eInteractionResult_Fail;
        level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::BAMBOO_PLACE, SoundSource::eSoundSource_Blocks,
                         0.7f, level->mRandom->nextFloat() * 0.2f + 0.9f, 16.0f);
        return InteractionResult::eInteractionResult_Success;
    }

    if (BlockItem::useOn(player, level, pos, hand, direction, hitX, hitY, hitZ, true)
            == InteractionResult::eInteractionResult_Success
        && Blocks::bamboo_sapling->mayPlace(level, pos))
    {
        if (simulate)
            return InteractionResult::eInteractionResult_Success;
        if (level->setBlock(pos, Blocks::bamboo_sapling->defaultBlockState(), Block::UPDATE_ALL, false))
        {
            level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::BAMBOO_SAPLING_PLACE,
                             SoundSource::eSoundSource_Blocks, 0.7f, level->mRandom->nextFloat() * 0.2f + 0.9f, 16.0f);
            itemInstance->shrink(1);
            return InteractionResult::eInteractionResult_Success;
        }
    }

    if (!Blocks::bamboo_sapling->mayPlace(level, besidePos))
        return InteractionResult::eInteractionResult_Fail;
    if (simulate)
        return InteractionResult::eInteractionResult_Success;
    if (!level->setBlock(besidePos, Blocks::bamboo_sapling->defaultBlockState(), Block::UPDATE_ALL, false))
        return InteractionResult::eInteractionResult_Fail;
    level->playSound(boost::shared_ptr<Player>(), besidePos, SoundEvents::BAMBOO_SAPLING_PLACE,
                     SoundSource::eSoundSource_Blocks, 0.7f, level->mRandom->nextFloat() * 0.2f + 0.9f, 16.0f);
    itemInstance->shrink(1);
    return InteractionResult::eInteractionResult_Success;
}

int BambooBlockItem::getLevelDataForAuxValue(int auxValue)
{
    return auxValue;
}

bool BambooBlockItem::isHandEquipped()
{
    return true;
}

bool BambooBlockItem::mayPlace(Level* level, const BlockPos& pos, const Direction*, boost::shared_ptr<Player>,
                               not_null_ptr<ItemInstance>)
{
    return mBlock->mayPlace(level, pos.above());
}
