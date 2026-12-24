#ifndef GAME_WORLD_BLOCK_SWEETBERRYBUSHBLOCK_HPP
#define GAME_WORLD_BLOCK_SWEETBERRYBUSHBLOCK_HPP

#include "game/core/Bush.hpp"
#include "game/world/block/BonemealableBlock.hpp"

class AABB;
class Random;
template <class T> class AbstractProperty;

class SweetBerryBushBlock : public Bush, public BonemealableBlock
{
public:
    static AbstractProperty<int>* AGE;

    SweetBerryBushBlock();

    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isPathfindable(LevelSource* levelSource, const BlockPos& pos);
    virtual bool canContainLiquid(const BlockState* state) const;
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void spawnResources(Level* level, const BlockPos& pos, const BlockState* state, int lootBonus);
    virtual bool mayPlace(Level* level, const BlockPos& pos);
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual void attack(Level* level, const BlockPos& pos, boost::shared_ptr<Player> player);
    virtual void entityInside(Level* level, const BlockPos& pos, const BlockState* state,
                              const boost::shared_ptr<Entity>& entity);
    virtual bool isSilkTouchable();
    virtual not_null_ptr<ItemInstance> getCloneItemInstance(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

    virtual bool isValidBonemealTarget(Level* level, const BlockPos& pos, const BlockState* state, bool isClientSide);
    virtual bool isBonemealSuccess(Level* level, Random* random, const BlockPos& pos, const BlockState* state);
    virtual void performBonemeal(Level* level, Random* random, const BlockPos& pos, const BlockState* state);

private:
    int getBerryCount(const BlockState* state, Random* random, int lootBonus);

    TextureAtlasSprite* mAgeIcons[4];
};

#endif
