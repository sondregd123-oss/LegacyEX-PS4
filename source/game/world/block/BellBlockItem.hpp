#ifndef GAME_WORLD_BLOCK_BELLBLOCKITEM_HPP
#define GAME_WORLD_BLOCK_BELLBLOCKITEM_HPP

#include "game/world/block/BlockItem.hpp"

class BellBlockItem : public BlockItem
{
public:
    BellBlockItem(Block* block);

    virtual InteractionResult::EInteractionResult useOn(boost::shared_ptr<Player> player, Level* level,
                                                        const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                        const Direction* direction, float hitX, float hitY, float hitZ,
                                                        bool simulate);
    virtual bool isHandEquipped();
};

#endif
