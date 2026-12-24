#include "game/item/SeedFoodItem.hpp"

#include "game/entity/mob/LivingEntity.hpp"
#include "game/world/generation/Player.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/core/Direction.hpp"
#ifdef MINECRAFT_PC
#include <algorithm>

#include "game/client/audio/SoundSource.hpp"
#include "game/world/block/BlockState.hpp"
#endif

SeedFoodItem::SeedFoodItem(int nutrition, float saturationModifier, Block* cropBlock, Block* soilBlock)
    : FoodItem(nutrition, saturationModifier, false),
      mCropBlock(cropBlock),
      mSoilBlock(soilBlock)
{
#ifdef MINECRAFT_PC
    mPlaceSound = NULL;
#endif
}

#ifdef MINECRAFT_PC
SeedFoodItem::SeedFoodItem(int nutrition, float saturationModifier, Block* cropBlock,
                           const std::vector<const BlockState*>& soilStates, const SoundEvent* placeSound)
    : FoodItem(nutrition, saturationModifier, false),
      mCropBlock(cropBlock),
      mSoilBlock(NULL),
      mSoilStates(soilStates),
      mPlaceSound(placeSound)
{
}
#endif

InteractionResult::EInteractionResult SeedFoodItem::useOn(boost::shared_ptr<Player> player, Level* level,
                                                          const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                          const Direction* direction, float hitX, float hitY,
                                                          float hitZ, bool simulate)
{
    not_null_ptr<ItemInstance> itemInstance = player->getItemInHand(hand);
#ifdef MINECRAFT_PC
    if (!mSoilStates.empty())
    {
        const BlockState* soil = level->getBlockState(pos);
        bool onSoil = std::find(mSoilStates.begin(), mSoilStates.end(), soil) != mSoilStates.end();
        if (direction != Direction::UP)
            return InteractionResult::eInteractionResult_Fail;
        bool mayUse = player->mayUseItemAt(pos.relative(direction), direction, itemInstance);
        if (!onSoil || !mayUse || !level->isEmptyBlock(pos.above()))
            return InteractionResult::eInteractionResult_Fail;
        if (simulate)
            return InteractionResult::eInteractionResult_Success;
        level->setBlock(pos.above(), mCropBlock->defaultBlockState(), Block::UPDATE_ALL | Block::UPDATE_IMMEDIATE,
                        false);
        level->playSound(boost::shared_ptr<Player>(), pos, mPlaceSound, SoundSource::eSoundSource_Blocks, 1.0f,
                         1.0f, 16.0f);
        itemInstance->shrink(1);
        return InteractionResult::eInteractionResult_Success;
    }
#endif
    if (direction != Direction::UP || !player->mayUseItemAt(pos.relative(direction), direction, itemInstance)
        || level->getBlockState(pos)->getBlock() != mSoilBlock || !level->isEmptyBlock(pos.above()))
    {
        return InteractionResult::eInteractionResult_Fail;
    }

    if (!simulate)
    {
        level->setBlock(pos.above(), mCropBlock->defaultBlockState(), Block::UPDATE_ALL | Block::UPDATE_IMMEDIATE,
                        false);
        itemInstance->shrink(1);
    }
    return InteractionResult::eInteractionResult_Success;
}
