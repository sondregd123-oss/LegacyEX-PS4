#include "game/world/block/BellBlockItem.hpp"

#include "game/core/Direction.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BellBlock.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/generation/Player.hpp"

BellBlockItem::BellBlockItem(Block* block) : BlockItem(block)
{
}

InteractionResult::EInteractionResult BellBlockItem::useOn(boost::shared_ptr<Player> player, Level* level,
                                                           const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                           const Direction* direction, float hitX, float hitY,
                                                           float hitZ, bool simulate)
{
    BlockPos placePos = pos;
    const Direction* placeDirection = direction;
    Block* block = level->getBlockState(pos)->getBlock();
    if (block == Blocks::snow_layer || block == Blocks::tallgrass || block == Blocks::sea_grass)
        placeDirection = Direction::UP;
    else if (!block->mayReplaceWithPlace(level, pos))
        placePos = pos.relative(direction);

    const BlockState* state = Blocks::bell->getStateForPlacement(level, placePos, placeDirection, 0.0f, 0.0f, 0.0f, 0,
                                                                 player);
    if (!BellBlock::canSurviveAs(state, level, placePos))
        return InteractionResult::eInteractionResult_Fail;
    return BlockItem::useOn(player, level, pos, hand, direction, hitX, hitY, hitZ, simulate);
}

bool BellBlockItem::isHandEquipped()
{
    return true;
}
