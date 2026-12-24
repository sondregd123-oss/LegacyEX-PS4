#ifdef MINECRAFT_PC

#include "game/world/block/JigsawBlock.hpp"

#include "game/core/Direction.hpp"
#include "game/core/Mirror.hpp"
#include "game/core/Rotation.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"

JigsawBlock::JigsawBlock() : DirectionalBlock(Material::AIR)
{
    Block::DerivedInit();
    registerDefaultState(
        mStateDefinition->any()->setValue<const Direction*>(DirectionalBlock::FACING_PROPERTY, Direction::SOUTH));
}

const BlockState* JigsawBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue<const Direction*>(DirectionalBlock::FACING_PROPERTY,
                                                           Direction::from3DDataValue(data & 7));
}

int JigsawBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(DirectionalBlock::FACING_PROPERTY)->get3DDataValue();
}

const BlockState* JigsawBlock::rotate(const BlockState* state, Rotation* rotation)
{
    return state->setValue<const Direction*>(DirectionalBlock::FACING_PROPERTY,
                                             rotation->rotate(state->getValue(DirectionalBlock::FACING_PROPERTY)));
}

const BlockState* JigsawBlock::mirror(const BlockState* state, Mirror* mirror)
{
    return state->rotate(mirror->getRotation(state->getValue(DirectionalBlock::FACING_PROPERTY)));
}

EBlockRenderShape JigsawBlock::getRenderShape(const BlockState* state)
{
    return BLOCK_RENDER_INVISIBLE;
}

bool JigsawBlock::mayReplaceWithPlace(LevelSource* levelSource, const BlockPos& pos)
{
    return true;
}

const AABB* JigsawBlock::getClipAABB(const BlockState* state, LevelSource* levelSource, const BlockPos& pos)
{
    return NULL;
}

bool JigsawBlock::isSolidRender(const BlockState* state) const
{
    return false;
}

bool JigsawBlock::mayPick(const BlockState* state, bool includeLiquid)
{
    return false;
}

void JigsawBlock::spawnResources(Level* level, const BlockPos& pos, const BlockState* state, float chance,
                                 int lootBonus)
{
}

const BlockState* JigsawBlock::getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                    float hitX, float hitY, float hitZ, int auxValue,
                                                    boost::shared_ptr<LivingEntity> placer)
{
    return defaultBlockState()->setValue<const Direction*>(
        DirectionalBlock::FACING_PROPERTY, Direction::getDirectionFromLivingEntity(pos, placer)->getOpposite());
}

BlockStateDefinition* JigsawBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {DirectionalBlock::FACING_PROPERTY};
    return new BlockStateDefinition(this, properties, 1);
}

#endif
