#ifndef GAME_WORLD_BLOCK_CARTOGRAPHYTABLEBLOCK_HPP
#define GAME_WORLD_BLOCK_CARTOGRAPHYTABLEBLOCK_HPP

#include <string>

#include "game/core/InteractionObject.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"

class DirectionProperty;
class IconRegister;
class Level;
class TextureAtlasSprite;

class CartographyTableBlock : public Block
{
public:
    class CartographyTable : public InteractionObject
    {
    public:
        CartographyTable(Level* level, const BlockPos& pos);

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

    CartographyTableBlock();

    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool TestUse();
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

private:
    TextureAtlasSprite* mTopIcon;
    TextureAtlasSprite* mSide1Icon;
    TextureAtlasSprite* mSide2Icon;
    TextureAtlasSprite* mSide3Icon;
};

#endif
