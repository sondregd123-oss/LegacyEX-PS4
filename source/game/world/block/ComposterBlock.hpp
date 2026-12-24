#ifndef GAME_WORLD_BLOCK_COMPOSTERBLOCK_HPP
#define GAME_WORLD_BLOCK_COMPOSTERBLOCK_HPP

#include "game/world/block/Block.hpp"

class AABB;
class BlockStateDefinition;
class Container;
class IconRegister;
class Random;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class ComposterBlock : public Block
{
public:
    static AbstractProperty<int>* LEVEL;

    static const wchar_t* const TEXTURE_COMPOST;
    static const wchar_t* const TEXTURE_COMPOST_READY;
    static const wchar_t* const TEXTURE_TOP;
    static const wchar_t* const TEXTURE_SIDE;
    static const wchar_t* const TEXTURE_BOTTOM;

    ComposterBlock();

    virtual bool canProvideSupport(const BlockState* state, const Direction* direction, EBlockSupportType supportType);
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isCubeShaped(const BlockState* state);
    virtual bool isPathfindable(LevelSource* levelSource, const BlockPos& pos);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual EBlockFaceShape getBlockFaceShape(LevelSource* levelSource, const BlockState* state, const BlockPos& pos,
                                              const Direction* direction);
    virtual void addCollisionAABBs(const BlockState* state, Level* level, const BlockPos& pos, const AABB* entityBox,
                                   std::vector<AABB*>* collidingBoxes, boost::shared_ptr<Entity> entity,
                                   bool isActualState);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void onPlace(Level* level, const BlockPos& pos, const BlockState* state);
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState* state);
    virtual bool TestUse();
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual bool hasAnalogOutputSignal(const BlockState* state);
    virtual int getAnalogOutputSignal(const BlockState* state, Level* level, const BlockPos& pos);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

    static TextureAtlasSprite* getTexture(const std::wstring& name);

    static ComposterBlock* getComposter(Level* level, const BlockPos& pos);
    static bool insertItem(not_null_ptr<ItemInstance> item, Level* level, Block* block, const BlockPos& pos,
                           const BlockState* state);
    static not_null_ptr<ItemInstance> extractItem(Level* level, Block* block, const BlockPos& pos,
                                                  const BlockState* state);
    static bool insertFromContainer(Container* container, int slot, not_null_ptr<ItemInstance> item, Level* level,
                                    Block* block, const BlockPos& pos, const BlockState* state);

private:
    static int getChance(not_null_ptr<ItemInstance> item);
    static void popResource(Level* level, const BlockPos& pos);
    static void empty(Level* level, Block* block, const BlockPos& pos);

    TextureAtlasSprite* mCompostIcon;
    TextureAtlasSprite* mCompostReadyIcon;
    TextureAtlasSprite* mTopIcon;
    TextureAtlasSprite* mSideIcon;
    TextureAtlasSprite* mBottomIcon;
};

#endif
