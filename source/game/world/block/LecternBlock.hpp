#ifndef GAME_WORLD_BLOCK_LECTERNBLOCK_HPP
#define GAME_WORLD_BLOCK_LECTERNBLOCK_HPP

#include <boost/shared_ptr.hpp>

#include "game/item/not_null_ptr.hpp"
#include "game/world/block/BaseEntityBlock.hpp"

class AABB;
class DirectionProperty;
class IconRegister;
class ItemInstance;
class Level;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class LecternBlock : public BaseEntityBlock
{
public:
    static DirectionProperty* FACING;
    static AbstractProperty<bool>* POWERED;
    static AbstractProperty<bool>* HAS_BOOK;

    LecternBlock();

    static bool tryPlaceBook(Level* level, const BlockPos& pos, const BlockState* state,
                             not_null_ptr<ItemInstance> item);
    static bool hasBook(const BlockState* state);

    virtual bool canProvideSupport(const BlockState* state, const Direction* direction, EBlockSupportType supportType);
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual const BlockState* rotate(const BlockState* state, Rotation* rotation);
    virtual const BlockState* mirror(const BlockState* state, Mirror* mirror);
    virtual bool isCubeShaped(const BlockState* state);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual EBlockFaceShape getBlockFaceShape(LevelSource* levelSource, const BlockState* state, const BlockPos& pos,
                                              const Direction* direction);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState* state);
    virtual int getSpawnResourcesAuxValue(const BlockState* state);
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual void attack(Level* level, const BlockPos& pos, boost::shared_ptr<Player> player);
    virtual int getSignal(const BlockState* state, LevelSource* levelSource, const BlockPos& pos,
                          const Direction* direction);
    virtual bool isSignalSource(const BlockState* state);
    virtual int getDirectSignal(const BlockState* state, LevelSource* levelSource, const BlockPos& pos,
                                const Direction* direction);
    virtual void setPlacedBy(Level* level, const BlockPos& pos, const BlockState* state,
                             boost::shared_ptr<LivingEntity> placer, not_null_ptr<ItemInstance> itemInstance);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual bool playerWillDestroy(Level* level, const BlockPos& pos, const BlockState* state,
                                   boost::shared_ptr<Player> player);
    virtual bool hasAnalogOutputSignal(const BlockState* state);
    virtual int getAnalogOutputSignal(const BlockState* state, Level* level, const BlockPos& pos);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
    virtual boost::shared_ptr<BlockEntity> newBlockEntity(Level* level, int data);

private:
    static void placeBook(Level* level, const BlockPos& pos, const BlockState* state, not_null_ptr<ItemInstance> item);
    static bool takeBookFrom(Level* level, const BlockPos& pos, const BlockState* state);
    static void popBook(const BlockState* state, Level* level, const BlockPos& pos);

    TextureAtlasSprite* mSidesIcon;
    TextureAtlasSprite* mBaseIcon;
    TextureAtlasSprite* mFrontIcon;
    TextureAtlasSprite* mSidesIcon2;
    TextureAtlasSprite* mTopIcon;
};

#endif
