#ifndef GAME_WORLD_BLOCK_GRINDSTONEBLOCK_HPP
#define GAME_WORLD_BLOCK_GRINDSTONEBLOCK_HPP

#include <string>

#include "game/core/InteractionObject.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"

class AABB;
class DirectionProperty;
class IconRegister;
class Level;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class GrindstoneBlock : public Block
{
public:
    enum EAttachment
    {
        ATTACHMENT_FLOOR = 0,
        ATTACHMENT_CEILING = 1,
        ATTACHMENT_WALL = 2
    };

    class Grindstone : public InteractionObject
    {
    public:
        Grindstone(Level* level, const BlockPos& pos);

        virtual AbstractContainerMenu* createMenu(boost::shared_ptr<Inventory> inventory,
                                                  boost::shared_ptr<Player> player);
        virtual int getTypeId(bool large);
        virtual std::wstring getName();
        virtual std::wstring getCustomName();
        virtual bool hasCustomName();
        virtual std::wstring getDisplayName();

    private:
        Level* mLevel;
        BlockPos mBlockPos;
    };

    static DirectionProperty* FACING;
    static AbstractProperty<int>* ATTACHMENT_TYPE;

    GrindstoneBlock();

    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isCubeShaped(const BlockState* state);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual bool canContainLiquid(const BlockState* state) const;
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual bool shouldRenderFace(const BlockState* state, LevelSource* levelSource, const BlockPos& pos,
                                  const Direction* direction);
    virtual EBlockFaceShape getBlockFaceShape(LevelSource* levelSource, const BlockState* state, const BlockPos& pos,
                                              const Direction* direction);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block* block,
                                 const BlockPos& fromPos);
    virtual bool TestUse();
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual bool canSurvive(Level* level, const BlockPos& pos, const BlockState* state);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

private:
    TextureAtlasSprite* mRoundIcon;
    TextureAtlasSprite* mPivotIcon;
    TextureAtlasSprite* mLegIcon;
};

#endif
