#include "game/world/block/ScaffoldingBlockItem.hpp"

#include "game/core/Direction.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/chunk/LevelChunk.hpp"
#include "game/world/generation/Player.hpp"
#include "game/core/GenericStats.hpp"

ScaffoldingBlockItem::ScaffoldingBlockItem(Block* block) : BlockItem(block)
{
    setMaxDamage(0);
    setStackedByData(true);
}

InteractionResult::EInteractionResult ScaffoldingBlockItem::useOn(boost::shared_ptr<Player> player, Level* level,
                                                                  const BlockPos& pos,
                                                                  InteractionHand::EInteractionHand hand,
                                                                  const Direction* direction, float hitX, float hitY,
                                                                  float hitZ, bool simulate)
{
    BlockPos placePos = pos;
    Block* clicked = level->getBlock(pos);
    bool onColumn = false;
    if (pos.y >= 0 && pos.y < level->getMaxBuildHeight() && clicked == Blocks::scaffolding && !level->isEmptyBlock(pos))
        onColumn = direction == Direction::UP || direction == Direction::DOWN;
    else if (!level->isEmptyBlock(placePos) && level->getBlock(placePos) == Blocks::scaffolding)
        onColumn = true;

    if (!onColumn)
        return BlockItem::useOn(player, level, pos, hand, direction, hitX, hitY, hitZ, simulate);
    if (level->mIsClientSide)
        return InteractionResult::eInteractionResult_Success;

    LevelChunk* chunk = level->getChunkAt(placePos);
    int y = placePos.y;
    if (y < chunk->getHighestSectionPosition() + 16)
    {
        for (--y;;)
        {
            placePos = BlockPos(placePos.x, y + 2, placePos.z);
            if (level->getBlock(placePos) != Blocks::scaffolding)
                break;
            y++;
            if (y >= chunk->getHighestSectionPosition() + 15)
                break;
        }
    }
    InteractionResult::EInteractionResult result =
        BlockItem::useOn(player, level, placePos, hand, Direction::UP, hitX, hitY, hitZ, simulate);
#ifdef MINECRAFT_PC
    if (result == InteractionResult::eInteractionResult_Success && !simulate && player != NULL
        && placePos.y == level->getMaxBuildHeight() - 1 && level->getBlock(placePos) == Blocks::scaffolding)
        player->awardStat(GenericStats::topOfTheWorld(), GenericStats::param_noArgs());
#endif
    return result;
}

bool ScaffoldingBlockItem::mayPlace(Level* level, const BlockPos& pos, const Direction*, boost::shared_ptr<Player>,
                                    not_null_ptr<ItemInstance>)
{
    return mBlock->mayPlace(level, pos.above());
}
