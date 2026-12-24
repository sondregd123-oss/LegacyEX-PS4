#ifndef GAME_WORLD_BLOCK_WOODBLOCK_HPP
#define GAME_WORLD_BLOCK_WOODBLOCK_HPP

#include "game/world/block/Block.hpp"

class BlockState;
class BlockStateDefinition;
class BlockTooltipDataHolder;
class Direction;
class IconRegister;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class WoodBlock : public Block
{
public:
    static AbstractProperty<int>* WOOD_TYPE;
    static AbstractProperty<bool>* STRIPPED;

    WoodBlock();
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isStrippable(const BlockState* state);
    virtual const BlockState* getStrippedBlock(const BlockState* state);
    virtual int getSpawnResourcesAuxValue(const BlockState* state);
    virtual int getDescriptionId(int auxValue);
    virtual int getUseDescriptionId(int auxValue);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();

    using Block::isStrippable;

private:
    TextureAtlasSprite* mIcons[6][2];
};

#endif
