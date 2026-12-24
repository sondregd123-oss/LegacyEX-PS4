#ifndef GAME_WORLD_BLOCK_JIGSAWBLOCK_HPP
#define GAME_WORLD_BLOCK_JIGSAWBLOCK_HPP

#ifdef MINECRAFT_PC

#include "game/world/block/DirectionalBlock.hpp"

class JigsawBlock : public DirectionalBlock
{
public:
    JigsawBlock();

    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual const BlockState* rotate(const BlockState* state, Rotation* rotation);
    virtual const BlockState* mirror(const BlockState* state, Mirror* mirror);
    virtual EBlockRenderShape getRenderShape(const BlockState* state);
    virtual bool mayReplaceWithPlace(LevelSource* levelSource, const BlockPos& pos);
    virtual const AABB* getClipAABB(const BlockState* state, LevelSource* levelSource, const BlockPos& pos);
    virtual bool isSolidRender(const BlockState* state) const;
    virtual bool mayPick(const BlockState* state, bool includeLiquid);
    virtual void spawnResources(Level* level, const BlockPos& pos, const BlockState* state, float chance,
                                int lootBonus);
    virtual const BlockState* getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                   float hitX, float hitY, float hitZ, int auxValue,
                                                   boost::shared_ptr<LivingEntity> placer);
    virtual BlockStateDefinition* createBlockStateDefinition();
};

#endif

#endif
