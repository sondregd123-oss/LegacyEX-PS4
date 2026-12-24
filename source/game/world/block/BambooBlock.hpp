#ifndef GAME_WORLD_BLOCK_BAMBOOBLOCK_HPP
#define GAME_WORLD_BLOCK_BAMBOOBLOCK_HPP

#include "game/world/block/Block.hpp"
#include "game/world/block/BonemealableBlock.hpp"

class AABB;
class Random;
template <class T> class AbstractProperty;

class BambooBlock : public Block, public BonemealableBlock
{
public:
    static AbstractProperty<int>* LEAF_SIZE;
    static AbstractProperty<int>* THICKNESS;

    BambooBlock();

    static unsigned int getColumnSeed(const BlockPos& pos);
    static float getOffsetX(unsigned int seed);
    static float getOffsetZ(unsigned int seed);

    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isCubeShaped(const BlockState* state);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual bool isWaterBlocking() const;
    virtual bool canContainLiquid(const BlockState* state) const;
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual EBlockFaceShape getBlockFaceShape(LevelSource* levelSource, const BlockState* state, const BlockPos& pos,
                                              const Direction* direction);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block* block,
                                 const BlockPos& fromPos);
    virtual void onPlace(Level* level, const BlockPos& pos, const BlockState* state);
    virtual Item* getResource(const BlockState* state, Random* random, int lootBonus);
    virtual bool mayPlace(Level* level, const BlockPos& pos);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos,
                               const BlockState* state, boost::shared_ptr<BlockEntity> blockEntity,
                               not_null_ptr<ItemInstance> tool);
    virtual bool isSilkTouchable();
    virtual bool canSurvive(Level* level, const BlockPos& pos, const BlockState* state);
    virtual not_null_ptr<ItemInstance> getCloneItemInstance(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual std::wstring getTileItemIconName();
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

    virtual bool isValidBonemealTarget(Level* level, const BlockPos& pos, const BlockState* state, bool isClientSide);
    virtual bool isBonemealSuccess(Level* level, Random* random, const BlockPos& pos, const BlockState* state);
    virtual void performBonemeal(Level* level, Random* random, const BlockPos& pos, const BlockState* state);

    const BlockState* getGrowthState(Level* level, const BlockPos& pos);

private:
    bool findGrowthPosition(Level* level, const BlockPos& pos, BlockPos& growthPos);

    TextureAtlasSprite* mIcons[4];
};

#endif
