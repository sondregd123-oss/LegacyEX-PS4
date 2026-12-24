#ifndef GAME_WORLD_BLOCK_CAMPFIREBLOCK_HPP
#define GAME_WORLD_BLOCK_CAMPFIREBLOCK_HPP

#include "game/world/block/BaseEntityBlock.hpp"

class AABB;
class BlockStateDefinition;
class CampfireBlockEntity;
class DirectionProperty;
class IconRegister;
class Item;
class LivingEntity;
class Random;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class CampfireBlock : public BaseEntityBlock
{
public:
    static DirectionProperty* FACING;
    static AbstractProperty<bool>* EXTINGUISHED;

    CampfireBlock();
    virtual bool canProvideSupport(const BlockState* state, const Direction* direction, EBlockSupportType supportType);
    virtual int getLightEmission(const BlockState* state);
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isCubeShaped(const BlockState* state);
    virtual bool isPathfindable(LevelSource* levelSource, const BlockPos& pos);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual bool isWaterBlocking() const;
    virtual bool canContainLiquid(const BlockState* state) const;
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void animateTick(const BlockState* state, Level* level, const BlockPos& pos, Random* random);
    virtual void neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block* block,
                                 const BlockPos& fromPos);
    virtual void onPlace(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void spawnResources(Level* level, const BlockPos& pos, const BlockState* state, float chance,
                                int lootBonus);
    virtual bool mayPlace(Level* level, const BlockPos& pos);
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual void stepOn(Level* level, const BlockPos& pos, boost::shared_ptr<Entity> entity);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int data,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual void entityInside(Level* level, const BlockPos& pos, const BlockState* state,
                              const boost::shared_ptr<Entity>& entity);
    virtual bool waterSpreadCausesSpawn();
    virtual void playerDestroy(Level* level, boost::shared_ptr<Player> player, const BlockPos& pos,
                               const BlockState* state, boost::shared_ptr<BlockEntity> blockEntity,
                               not_null_ptr<ItemInstance> tool);
    virtual bool isSilkTouchable();
    virtual not_null_ptr<ItemInstance> getSilkTouchItemInstance(const BlockState* state);
    virtual bool canSurvive(Level* level, const BlockPos& pos, const BlockState* state);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual not_null_ptr<ItemInstance> getCloneItemInstance(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual std::wstring getTileItemIconName();
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
    virtual boost::shared_ptr<BlockEntity> newBlockEntity(Level* level, int data);

    static bool extinguish(Level* level, const BlockPos& pos, bool needWater);
    static bool relight(Level* level, const BlockPos& pos);

private:
    static bool isIgniter(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> item);
    static bool isShovel(not_null_ptr<ItemInstance> item);
    static boost::shared_ptr<CampfireBlockEntity> getCampfire(Level* level, const BlockPos& pos);

    TextureAtlasSprite* mFireIcon;
    TextureAtlasSprite* mLogIcon;
    TextureAtlasSprite* mLitLogIcon;
};

#endif
