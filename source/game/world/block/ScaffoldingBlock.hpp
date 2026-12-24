#ifndef GAME_WORLD_BLOCK_SCAFFOLDINGBLOCK_HPP
#define GAME_WORLD_BLOCK_SCAFFOLDINGBLOCK_HPP

#include "game/world/block/FallingBlock.hpp"

class AABB;
class HitResult;
class Random;
class Vec3;
template <class T> class AbstractProperty;

class ScaffoldingBlock : public FallingBlock
{
public:
    static AbstractProperty<int>* STABILITY;
    static AbstractProperty<bool>* STABILITY_CHECK;

    ScaffoldingBlock();

    static int getStability(Level* level, const BlockPos& pos);

    virtual bool isTopSolidBlocking(const BlockState* state);
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual bool isCubeShaped(const BlockState* state);
#ifdef MINECRAFT_PC
    virtual bool isPathfindable(LevelSource* levelSource, const BlockPos& fromPos, const BlockPos& pos);
#endif
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual bool isWaterBlocking() const;
    virtual bool canContainLiquid(const BlockState* state) const;
    virtual const AABB* getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual bool shouldRenderFace(const BlockState* state, LevelSource* levelSource, const BlockPos& pos,
                                  const Direction* direction);
    virtual EBlockFaceShape getBlockFaceShape(LevelSource* levelSource, const BlockState* state, const BlockPos& pos,
                                              const Direction* direction);
    virtual void addCollisionAABBs(const BlockState* state, Level* level, const BlockPos& pos, const AABB* entityBox,
                                   std::vector<AABB*>* collidingBoxes, boost::shared_ptr<Entity> entity,
                                   bool isActualState);
    virtual const AABB* getClipAABB(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual void tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random);
    virtual void animateTick(const BlockState* state, Level* level, const BlockPos& pos, Random* random);
    virtual void neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block* block,
                                 const BlockPos& fromPos);
    virtual void onPlace(Level* level, const BlockPos& pos, const BlockState* state);
    virtual HitResult* clip(const BlockState* state, Level* level, const BlockPos& pos, Vec3* from, Vec3* to);
    using Block::clip;
    virtual int getRenderLayer();
    virtual bool mayPlace(Level* level, const BlockPos& pos);
    using Block::mayPlace;
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual bool waterSpreadCausesSpawn();
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
    virtual unsigned int getDustColor(const BlockState* state);

private:
    TextureAtlasSprite* mTopIcon;
    TextureAtlasSprite* mSideIcon;
    TextureAtlasSprite* mBottomIcon;
};

#endif
