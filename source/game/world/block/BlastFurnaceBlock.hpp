#ifndef GAME_WORLD_BLOCK_BLASTFURNACEBLOCK_HPP
#define GAME_WORLD_BLOCK_BLASTFURNACEBLOCK_HPP

#include "game/world/block/FurnaceBlock.hpp"

class BlastFurnaceBlock : public FurnaceBlock
{
public:
    BlastFurnaceBlock(bool lit);
    virtual boost::shared_ptr<BlockEntity> newBlockEntity(Level* level, int data);
    virtual Item* getResource(const BlockState* state, Random* random, int lootBonus);
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual void setPlacedBy(Level* level, const BlockPos& pos, const BlockState* state,
                             boost::shared_ptr<LivingEntity> placer, not_null_ptr<ItemInstance> itemInstance);
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState* state);
    virtual not_null_ptr<ItemInstance> getCloneItemInstance(Level* level, const BlockPos& pos, const BlockState* state);
    virtual not_null_ptr<ItemInstance> getSilkTouchItemInstance(const BlockState* state);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
};

#endif
