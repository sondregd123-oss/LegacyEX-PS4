#ifndef GAME_WORLD_BLOCK_STONECUTTERBLOCK_HPP
#define GAME_WORLD_BLOCK_STONECUTTERBLOCK_HPP

#include <string>

#include "game/core/InteractionObject.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"

class AABB;
class Level;
class ItemInstance;
class Recipes;

class StonecutterBlock : public HorizontalDirectionalBlock
{
public:
    class Stonecutter : public InteractionObject
    {
    public:
        Stonecutter(Level* level, const BlockPos& pos);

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

    StonecutterBlock();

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
    virtual bool use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                     InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                     float hitZ, bool clientSide);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
#ifdef MINECRAFT_PC
    static void addRecipes(Recipes* recipes);
#endif

private:
#ifdef MINECRAFT_PC
    static void addCut(Recipes* recipes, ItemInstance* result, ItemInstance* ingredient);
    static void addCut(Recipes* recipes, ItemInstance* result, Block* ingredient);
#endif
    TextureAtlasSprite* mTopIcon;
    TextureAtlasSprite* mBottomIcon;
    TextureAtlasSprite* mSawIcon;
};

#endif
