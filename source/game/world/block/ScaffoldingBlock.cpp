#include "game/world/block/ScaffoldingBlock.hpp"

#include <cfloat>

#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/HitResult.hpp"
#include "game/core/IconRegister.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/DynamicLiquidBlock.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/StaticLiquidBlock.hpp"
#include "game/world/generation/Player.hpp"

AbstractProperty<int>* ScaffoldingBlock::STABILITY = static_cast<AbstractProperty<int>*>(
    IntegerProperty::create(L"stability", 0, 7));
AbstractProperty<bool>* ScaffoldingBlock::STABILITY_CHECK = static_cast<AbstractProperty<bool>*>(
    BooleanProperty::create(L"stabilityCheck"));

static const AABB* TOP_PLANK_SHAPE = AABB::newPermanent(0.0, 0.8125, 0.0, 1.0, 0.9375, 1.0);
static const AABB* LEG_SHAPES[4] = {AABB::newPermanent(0.0, 0.0, 0.0, 0.125, 1.0, 0.125),
                                    AABB::newPermanent(0.0, 0.0, 0.875, 0.125, 1.0, 1.0),
                                    AABB::newPermanent(0.875, 0.0, 0.0, 1.0, 1.0, 0.125),
                                    AABB::newPermanent(0.875, 0.0, 0.875, 1.0, 1.0, 1.0)};
static const AABB* BOTTOM_BAR_SHAPES[4] = {AABB::newPermanent(0.125, 0.0, 0.0, 0.875, 0.125, 0.125),
                                           AABB::newPermanent(0.0, 0.0, 0.125, 0.125, 0.125, 0.875),
                                           AABB::newPermanent(0.125, 0.0, 0.875, 0.875, 0.125, 1.0),
                                           AABB::newPermanent(0.875, 0.0, 0.125, 1.0, 0.125, 0.875)};

ScaffoldingBlock::ScaffoldingBlock() : FallingBlock(Material::SCAFFOLDING), mTopIcon(NULL), mSideIcon(NULL),
                                       mBottomIcon(NULL)
{
    DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue(STABILITY, 0)->setValue(STABILITY_CHECK, false));
}

BlockStateDefinition* ScaffoldingBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {STABILITY, STABILITY_CHECK};
    return new BlockStateDefinition(this, properties, 2);
}

const BlockState* ScaffoldingBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(STABILITY, data & 3)->setValue(STABILITY_CHECK, ((data >> 3) & 1) != 0);
}

int ScaffoldingBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(STABILITY) | (state->getValue(STABILITY_CHECK) ? 8 : 0);
}

int ScaffoldingBlock::getStability(Level* level, const BlockPos& pos)
{
    Block* belowBlock = level->getBlock(pos.below());
    const BlockState* belowState = level->getBlockState(pos.below());
    int stability = 7;
    if (belowBlock == Blocks::scaffolding)
    {
        stability = belowState->getValue(STABILITY);
    }
    else
    {
        if (belowState->canProvideSupport(Direction::UP, BLOCK_SUPPORT_EDGE))
            return 0;
        for (int i = 0; i < 4; i++)
        {
            const Direction* direction = Direction::from2DDataValue(i);
            Block* block = level->getBlock(pos.relative(direction));
            const BlockState* state = level->getBlockState(pos.relative(direction));
            if (block == Blocks::scaffolding && state->getValue(STABILITY) + 1 < stability)
                stability = state->getValue(STABILITY) + 1;
        }
    }
    return stability > 6 ? 7 : stability;
}

bool ScaffoldingBlock::isTopSolidBlocking(const BlockState*)
{
    return true;
}

bool ScaffoldingBlock::isCubeShaped(const BlockState*)
{
    return false;
}

#ifdef MINECRAFT_PC
bool ScaffoldingBlock::isPathfindable(LevelSource*, const BlockPos& fromPos, const BlockPos& pos)
{
    return fromPos.y <= pos.y;
}
#endif

EBlockRenderShape ScaffoldingBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_SCAFFOLDING;
}

bool ScaffoldingBlock::isWaterBlocking() const
{
    return true;
}

bool ScaffoldingBlock::canContainLiquid(const BlockState*) const
{
    return true;
}

const AABB* ScaffoldingBlock::getShape(const BlockState*, LevelSource*, const BlockPos&)
{
    return FULL_BLOCK_SHAPE;
}

bool ScaffoldingBlock::shouldRenderFace(const BlockState*, LevelSource*, const BlockPos&, const Direction*)
{
    return true;
}

EBlockFaceShape ScaffoldingBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&, const Direction*)
{
    return BLOCK_FACE_UNDEFINED;
}

void ScaffoldingBlock::addCollisionAABBs(const BlockState* state, Level* level, const BlockPos& pos,
                                         const AABB* entityBox, std::vector<AABB*>* collidingBoxes,
                                         boost::shared_ptr<Entity> entity, bool)
{
    if (entity != NULL && eTYPE_DERIVED_FROM(EntityType::PLAYER, entity->GetType())
        && boost::static_pointer_cast<Player>(entity)->mAbilities.mFlying)
        return;

    const AABB* box = NULL;
    if (state->getValue(STABILITY) != 7 && entity != NULL && !entity->isDescendingScaffolding())
    {
        const AABB* entityBounds = entity->mBoundingBox;
        if (entityBounds->mMinY >= static_cast<double>(pos.y + 1) && entityBounds->mMaxX > static_cast<double>(pos.x)
            && static_cast<double>(pos.x + 1) > entityBounds->mMinX
            && entityBounds->mMaxZ > static_cast<double>(pos.z)
            && static_cast<double>(pos.z + 1) > entityBounds->mMinZ)
            box = AABB::newTemp(getShape(state, level, pos));
        else
            box = getClipAABB(state, level, pos);
    }
    else
    {
        box = getClipAABB(state, level, pos);
    }
    addCollisionAABB(pos, entityBox, collidingBoxes, box);
}

const AABB* ScaffoldingBlock::getClipAABB(const BlockState*, LevelSource*, const BlockPos&)
{
    return NULL;
}

bool ScaffoldingBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void ScaffoldingBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random)
{
    const BlockState* current = level->getBlockState(pos);
    int stability = getStability(level, pos);
    int flags = stability == current->getValue(STABILITY) ? Block::UPDATE_INVISIBLE : Block::UPDATE_ALL;
    level->setBlock(pos, current->setValue(STABILITY, stability), flags, false);
    if (stability >= 7)
    {
        if (level->getBlockState(pos)->getValue(STABILITY_CHECK))
        {
            popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::scaffolding))));
            level->setBlock(pos, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
        }
        else
        {
            FallingBlock::tick(level, pos, state, random);
        }
    }
    if (level->getBlock(pos) == Blocks::scaffolding)
    {
        const BlockState* checked = level->getBlockState(pos);
        if (!checked->getValue(STABILITY_CHECK))
            level->setBlock(pos, checked->setValue(STABILITY_CHECK, true), Block::UPDATE_ALL, false);
    }
}

void ScaffoldingBlock::animateTick(const BlockState* state, Level* level, const BlockPos& pos, Random* random)
{
    if (level->getBlock(pos)->defaultBlockState()->getValue(STABILITY) == 6)
        FallingBlock::animateTick(state, level, pos, random);
}

void ScaffoldingBlock::neighborChanged(const BlockState*, Level* level, const BlockPos& pos, Block*, const BlockPos&)
{
    if (level->getBlockState(pos)->getValue(STABILITY) != getStability(level, pos))
        level->addToTickNextTick(pos, this, 1);
}

void ScaffoldingBlock::onPlace(Level* level, const BlockPos& pos, const BlockState* state)
{
    const BlockState* current = level->getBlockState(pos);
    int stability = getStability(level, pos);
    int flags = stability == current->getValue(STABILITY) ? Block::UPDATE_INVISIBLE : Block::UPDATE_ALL;
    level->setBlock(pos, current->setValue(STABILITY, stability), flags, false);
    FallingBlock::onPlace(level, pos, state);
}

HitResult* ScaffoldingBlock::clip(const BlockState*, Level* level, const BlockPos& pos, Vec3* from, Vec3* to)
{
    HitResult* fullHit = Block::clip(pos, from, to, FULL_BLOCK_SHAPE);
    const Direction* face = fullHit != NULL ? fullHit->mDirection : Direction::DOWN;

    std::vector<HitResult*> hits;
    const AABB* parts[5] = {TOP_PLANK_SHAPE, LEG_SHAPES[0], LEG_SHAPES[1], LEG_SHAPES[2], LEG_SHAPES[3]};
    for (int i = 0; i < 5; i++)
    {
        HitResult* hit = Block::clip(pos, from, to, parts[i]);
        if (hit != NULL && hit->mType != HitResult::MISS)
        {
            hit->mDirection = face;
            hits.push_back(hit);
        }
    }
    if (!level->getBlockState(pos.below())->canProvideSupport(Direction::UP, BLOCK_SUPPORT_EDGE))
    {
        for (int i = 0; i < 4; i++)
        {
            HitResult* hit = Block::clip(pos, from, to, BOTTOM_BAR_SHAPES[i]);
            if (hit != NULL && hit->mType != HitResult::MISS)
            {
                hit->mDirection = face;
                hits.push_back(hit);
            }
        }
    }

    HitResult* nearest = NULL;
    double nearestDistance = FLT_MAX;
    for (std::vector<HitResult*>::iterator it = hits.begin(); it != hits.end(); ++it)
    {
        if (*it == NULL || (*it)->mType == HitResult::MISS)
            continue;
        double distance = (*it)->mLocation->distanceTo(to);
        if (nearestDistance > distance)
        {
            nearestDistance = distance;
            nearest = *it;
        }
    }
    return nearest;
}

int ScaffoldingBlock::getRenderLayer()
{
    return 0;
}

bool ScaffoldingBlock::mayPlace(Level* level, const BlockPos& pos)
{
    int stability = getStability(level, pos);
    Block* belowBlock = level->getBlock(pos.below());
    bool supported = level->getBlockState(pos.below())->canProvideSupport(Direction::UP, BLOCK_SUPPORT_EDGE);
    if (stability >= 7 && !supported && belowBlock != Blocks::air && belowBlock != Blocks::water
        && belowBlock != Blocks::flowing_water)
        return false;
    Block* block = level->getBlock(pos);
    return block != Blocks::lava && block != Blocks::flowing_lava;
}

const BlockState* ScaffoldingBlock::getStateForPlacement(Level* level, const BlockPos& pos, const Direction*, float,
                                                         float, float, int, boost::shared_ptr<LivingEntity>)
{
    return defaultBlockState()->setValue(STABILITY, getStability(level, pos));
}

bool ScaffoldingBlock::waterSpreadCausesSpawn()
{
    return false;
}

void ScaffoldingBlock::registerIcons(IconRegister* iconRegister)
{
    mTopIcon = iconRegister->registerIcon(L"scaffolding_top");
    mSideIcon = iconRegister->registerIcon(L"scaffolding_side");
    mBottomIcon = iconRegister->registerIcon(L"scaffolding_bottom");
}

TextureAtlasSprite* ScaffoldingBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mTopIcon;
    if (direction == Direction::DOWN)
        return mBottomIcon;
    return mSideIcon;
}

unsigned int ScaffoldingBlock::getDustColor(const BlockState*)
{
    return 0xffe6c775;
}
