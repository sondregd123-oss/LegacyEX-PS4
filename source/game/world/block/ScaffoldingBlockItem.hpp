#ifndef GAME_WORLD_BLOCK_SCAFFOLDINGBLOCKITEM_HPP
#define GAME_WORLD_BLOCK_SCAFFOLDINGBLOCKITEM_HPP

#include "game/world/block/BlockItem.hpp"

class ScaffoldingBlockItem : public BlockItem
{
public:
    explicit ScaffoldingBlockItem(Block* block);

    virtual InteractionResult::EInteractionResult useOn(boost::shared_ptr<Player> player, Level* level,
                                                        const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                        const Direction* direction, float hitX, float hitY, float hitZ,
                                                        bool simulate);
    virtual bool mayPlace(Level* level, const BlockPos& pos, const Direction* direction,
                          boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> itemInstance);
};

#endif
