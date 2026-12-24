#ifndef GAME_WORLD_BLOCK_BARRELBLOCK_HPP
#define GAME_WORLD_BLOCK_BARRELBLOCK_HPP

#include "game/world/block/BaseEntityBlock.hpp"

class BlockStateDefinition;
class DirectionProperty;
class IconRegister;
class TextureAtlasSprite;
template <class T> class AbstractProperty;

class BarrelBlock : public BaseEntityBlock
{
public:
    static DirectionProperty* FACING;
    static AbstractProperty<bool>* OPEN;

    BarrelBlock();
    virtual unsigned int GetInteractTooltip(const BlockTooltipDataHolder& tooltipData);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual void onRemove(Level* level, const BlockPos& pos, const BlockState* state);
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual EPistonPushReaction getPistonPushReaction(const BlockState* state);
    virtual bool hasAnalogOutputSignal(const BlockState* state);
    virtual int getAnalogOutputSignal(const BlockState* state, Level* level, const BlockPos& pos);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
    virtual boost::shared_ptr<BlockEntity> newBlockEntity(Level* level, int data);

    int getFaceRotation(int face, const BlockState* state);

private:
    TextureAtlasSprite* mFaceIcons[6];
};

#endif
