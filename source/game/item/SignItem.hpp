#ifndef GAME_ITEM_SIGNITEM_HPP
#define GAME_ITEM_SIGNITEM_HPP

#include <boost/shared_ptr.hpp>
#ifdef MINECRAFT_PC
#include <map>
#include <utility>
#endif

#include "game/core/InteractionHand.hpp"
#include "game/core/InteractionResult.hpp"
#include "game/item/Item.hpp"

class Block;
class BlockPos;
class Direction;
class Level;
class Player;

class SignItem : public Item
{
public:
    SignItem();
#ifdef MINECRAFT_PC
    explicit SignItem(int woodType);
#endif

    virtual InteractionResult::EInteractionResult useOn(boost::shared_ptr<Player> player, Level* level,
                                                        const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                        const Direction* direction, float hitX, float hitY, float hitZ,
                                                        bool simulate);

#ifdef MINECRAFT_PC
private:
    int mWoodType;
    std::map<int, std::pair<Block*, Block*> > mSignBlocks;
#endif
};

#endif
