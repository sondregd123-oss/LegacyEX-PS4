#ifndef GAME_WORLD_BLOCK_LOOMBLOCK_HPP
#define GAME_WORLD_BLOCK_LOOMBLOCK_HPP

#include <string>

#include "game/core/InteractionObject.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"

class Level;

class LoomBlock : public HorizontalDirectionalBlock
{
public:
    class Loom : public InteractionObject
    {
    public:
        Loom(Level* level, const BlockPos& pos);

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

    LoomBlock();

    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual const BlockState* rotate(const BlockState* state, Rotation* rotation);
    virtual const BlockState* mirror(const BlockState* state, Mirror* mirror);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual int getSpawnResourcesAuxValue(const BlockState* state);
    virtual bool TestUse();
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

private:
    TextureAtlasSprite* mTopIcon;
    TextureAtlasSprite* mFrontIcon;
    TextureAtlasSprite* mBottomIcon;
};

#endif
