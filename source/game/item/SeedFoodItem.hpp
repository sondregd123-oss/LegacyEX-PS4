#ifndef GAME_ITEM_SEEDFOODITEM_HPP
#define GAME_ITEM_SEEDFOODITEM_HPP

#include <vector>
#include <boost/shared_ptr.hpp>

#include "game/core/InteractionHand.hpp"
#include "game/core/InteractionResult.hpp"
#include "game/item/FoodItem.hpp"

class Block;
class BlockPos;
class BlockState;
class Direction;
class Level;
class Player;
class SoundEvent;

class SeedFoodItem : public FoodItem
{
public:
    SeedFoodItem(int nutrition, float saturationModifier, Block* cropBlock, Block* soilBlock);
#ifdef MINECRAFT_PC
    SeedFoodItem(int nutrition, float saturationModifier, Block* cropBlock,
                 const std::vector<const BlockState*>& soilStates, const SoundEvent* placeSound);
#endif
    virtual InteractionResult::EInteractionResult useOn(boost::shared_ptr<Player> player, Level* level,
                                                        const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                        const Direction* direction, float hitX, float hitY, float hitZ,
                                                        bool simulate);

private:
    Block* mCropBlock;
    Block* mSoilBlock;
#ifdef MINECRAFT_PC
    std::vector<const BlockState*> mSoilStates;
    const SoundEvent* mPlaceSound;
#endif
};

#endif
