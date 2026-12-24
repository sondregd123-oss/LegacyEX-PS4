#ifndef GAME_WORLD_BLOCK_BELLBLOCK_HPP
#define GAME_WORLD_BLOCK_BELLBLOCK_HPP

#include "game/world/block/BaseEntityBlock.hpp"

class AABB;
class BellBlockEntity;
class BlockStateDefinition;
class DirectionProperty;
class IconRegister;
class LivingEntity;
class Random;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class BellBlock : public BaseEntityBlock
{
public:
    enum EAttachment
    {
        ATTACHMENT_FLOOR = 0,
        ATTACHMENT_CEILING = 1,
        ATTACHMENT_SINGLE_WALL = 2,
        ATTACHMENT_DOUBLE_WALL = 3
    };

    static DirectionProperty* FACING;
    static AbstractProperty<int>* ATTACHMENT;

    BellBlock();
    virtual bool isTopSolidBlocking(const BlockState* state);
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isViewBlocking(const BlockState* state);
    virtual bool isCubeShaped(const BlockState* state);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual bool canContainLiquid(const BlockState* state) const;
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block* block,
                                 const BlockPos& fromPos);
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int data,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual void entityInside(Level* level, const BlockPos& pos, const BlockState* state,
                              const boost::shared_ptr<Entity>& entity);
    virtual bool canSurvive(Level* level, const BlockPos& pos, const BlockState* state);
#ifdef MINECRAFT_PC
    virtual void onProjectileHit(Level* level, const BlockPos& pos);
    virtual bool isProjectileSensitive();
#endif
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual std::wstring getTileItemIconName();
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
    virtual boost::shared_ptr<BlockEntity> newBlockEntity(Level* level, int data);

    static bool canSurviveAs(const BlockState* state, Level* level, const BlockPos& pos);

private:
    static bool canRingFrom(const BlockState* state, const Direction* playerDirection);
    static boost::shared_ptr<BellBlockEntity> getBell(Level* level, const BlockPos& pos);

    TextureAtlasSprite* mTopIcon;
    TextureAtlasSprite* mBottomIcon;
};

#endif
