#ifndef GAME_WORLD_BLOCK_BAMBOOSAPLINGBLOCK_HPP
#define GAME_WORLD_BLOCK_BAMBOOSAPLINGBLOCK_HPP

#include "game/world/block/SaplingBlock.hpp"

class BambooSaplingBlock : public SaplingBlock
{
public:
    BambooSaplingBlock();

    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual Item* getResource(const BlockState* state, Random* random, int lootBonus);
    virtual bool mayPlace(Level* level, const BlockPos& pos);
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos,
                               const BlockState* state, boost::shared_ptr<BlockEntity> blockEntity,
                               not_null_ptr<ItemInstance> tool);
    virtual not_null_ptr<ItemInstance> getSilkTouchItemInstance(const BlockState* state);
    virtual bool canSurvive(Level* level, const BlockPos& pos, const BlockState* state);
    virtual int getDescriptionId(int data);
    virtual not_null_ptr<ItemInstance> getCloneItemInstance(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);

    virtual bool isValidBonemealTarget(Level* level, const BlockPos& pos, const BlockState* state, bool isClientSide);
    virtual bool isBonemealSuccess(Level* level, Random* random, const BlockPos& pos, const BlockState* state);
    virtual void performBonemeal(Level* level, Random* random, const BlockPos& pos, const BlockState* state);

private:
    void growBamboo(Level* level, const BlockPos& pos);

    TextureAtlasSprite* mIcon;
};

#endif
