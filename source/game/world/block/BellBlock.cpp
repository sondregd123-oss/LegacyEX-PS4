#include "game/world/block/BellBlock.hpp"
#include "game/world/block/Blocks.hpp"

#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BellBlockEntity.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HopperBlock.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/generation/Player.hpp"

DirectionProperty* BellBlock::FACING = NULL;
AbstractProperty<int>* BellBlock::ATTACHMENT =
    static_cast<AbstractProperty<int>*>(IntegerProperty::create(L"attachment", 0, 3));

static const AABB* FLOOR_NORTH_SOUTH_SHAPE = AABB::newPermanent(0.0, 0.0, 0.25, 1.0, 0.8125, 0.75);
static const AABB* FLOOR_EAST_WEST_SHAPE = AABB::newPermanent(0.25, 0.0, 0.0, 0.75, 0.8125, 1.0);
static const AABB* CEILING_SHAPE = AABB::newPermanent(0.25, 0.25, 0.25, 0.75, 1.0, 0.75);
static const AABB* DOUBLE_WALL_NORTH_SOUTH_SHAPE = AABB::newPermanent(0.25, 0.25, 0.0, 0.75, 1.0, 1.0);
static const AABB* DOUBLE_WALL_EAST_WEST_SHAPE = AABB::newPermanent(0.0, 0.25, 0.25, 1.0, 1.0, 0.75);
static const AABB* SINGLE_WALL_NORTH_SHAPE = AABB::newPermanent(0.25, 0.25, 0.1875, 0.75, 0.9375, 1.0);
static const AABB* SINGLE_WALL_SOUTH_SHAPE = AABB::newPermanent(0.25, 0.25, 0.0, 0.75, 0.9375, 0.8125);
static const AABB* SINGLE_WALL_EAST_SHAPE = AABB::newPermanent(0.0, 0.25, 0.25, 0.8125, 0.9375, 0.75);
static const AABB* SINGLE_WALL_WEST_SHAPE = AABB::newPermanent(0.1875, 0.25, 0.25, 1.0, 0.9375, 0.75);

static const wchar_t* const SIDE_TEXTURE = L"bell_side";
static const wchar_t* const TOP_TEXTURE = L"bell_top";
static const wchar_t* const BOTTOM_TEXTURE = L"bell_bottom";

static bool isNorthSouth(const Direction* direction)
{
    return direction == Direction::NORTH || direction == Direction::SOUTH;
}

static bool providesSupportAsDataZero(Level* level, const BlockPos& pos, const Direction* direction)
{
    Block* block = level->getBlock(pos);
    return block->canProvideSupport(block->getBlockState(0), direction, BLOCK_SUPPORT_ANY);
}

BellBlock::BellBlock() : BaseEntityBlock(Material::METAL)
{
    mTopIcon = NULL;
    mBottomIcon = NULL;
    FACING = HorizontalDirectionalBlock::FACING;
    Block::DerivedInit();
    mFullBlock = false;
    registerDefaultState(mStateDefinition->any()
                             ->setValue(FACING, Direction::NORTH)
                             ->setValue(ATTACHMENT, static_cast<int>(ATTACHMENT_FLOOR)));
}

bool BellBlock::isTopSolidBlocking(const BlockState*)
{
    return false;
}

unsigned int BellBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if (canRingFrom(tooltipData.m_pBlockState, tooltipData.m_pPlayer->getDirection()))
        return IDS_TOOLTIPS_USE;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* BellBlock::getBlockState(int data)
{
    return defaultBlockState()
        ->setValue(FACING, Direction::from2DDataValue(data & 3))
        ->setValue(ATTACHMENT, (data >> 2) & 3);
}

int BellBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(FACING)->get2DDataValue() | (state->getValue(ATTACHMENT) << 2);
}

bool BellBlock::isViewBlocking(const BlockState*)
{
    return false;
}

bool BellBlock::isCubeShaped(const BlockState*)
{
    return false;
}

EBlockRenderShape BellBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_BELL;
}

bool BellBlock::canContainLiquid(const BlockState*) const
{
    return true;
}

const AABB* BellBlock::getShape(const BlockState* state, LevelSource*, const BlockPos&)
{
    const Direction* facing = state->getValue(FACING);
    switch (state->getValue(ATTACHMENT))
    {
    case ATTACHMENT_FLOOR:
        return isNorthSouth(facing) ? FLOOR_NORTH_SOUTH_SHAPE : FLOOR_EAST_WEST_SHAPE;
    case ATTACHMENT_CEILING:
        return CEILING_SHAPE;
    case ATTACHMENT_DOUBLE_WALL:
        return isNorthSouth(facing) ? DOUBLE_WALL_NORTH_SOUTH_SHAPE : DOUBLE_WALL_EAST_WEST_SHAPE;
    default:
        if (facing == Direction::NORTH)
            return SINGLE_WALL_NORTH_SHAPE;
        if (facing == Direction::SOUTH)
            return SINGLE_WALL_SOUTH_SHAPE;
        if (facing == Direction::EAST)
            return SINGLE_WALL_EAST_SHAPE;
        return SINGLE_WALL_WEST_SHAPE;
    }
}

bool BellBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void BellBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random*)
{
    if (canSurvive(level, pos, state))
        return;
    popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::bell))));
    level->setBlock(pos, Blocks::air->defaultBlockState(), 3, false);
}

void BellBlock::neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block*, const BlockPos&)
{
    if (!canSurvive(level, pos, state))
        level->addToTickNextTick(pos, this, 0);
}

bool BellBlock::use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                    InteractionHand::EInteractionHand, const Direction*, float, float, float, bool)
{
    const Direction* playerDirection = player->getDirection();
    if (!canRingFrom(state, playerDirection))
        return false;
    boost::shared_ptr<BellBlockEntity> bell = getBell(level, pos);
    if (bell != NULL)
        bell->ring(playerDirection, level, true);
    return true;
}

const BlockState* BellBlock::getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                  float, float, float, int, boost::shared_ptr<LivingEntity> placer)
{
    if (direction == Direction::UP || direction == Direction::DOWN)
    {
        int attachment = direction == Direction::UP ? ATTACHMENT_FLOOR : ATTACHMENT_CEILING;
        return defaultBlockState()
            ->setValue(FACING, placer->getDirection()->getOpposite())
            ->setValue(ATTACHMENT, attachment);
    }

    bool doubleWall = providesSupportAsDataZero(level, pos.relative(direction), direction->getOpposite());
    return defaultBlockState()
        ->setValue(FACING, direction)
        ->setValue(ATTACHMENT, static_cast<int>(doubleWall ? ATTACHMENT_DOUBLE_WALL : ATTACHMENT_SINGLE_WALL));
}

void BellBlock::entityInside(Level* level, const BlockPos& pos, const BlockState* state,
                             const boost::shared_ptr<Entity>& entity)
{
    if ((entity->GetType() & EntityType::ITEM_ENTITY) != EntityType::ITEM_ENTITY)
        return;
    boost::shared_ptr<BellBlockEntity> bell = getBell(level, pos);
    if (bell == NULL)
        return;
    if (fabs(entity->mXd) <= 0.0005 || fabs(entity->mYd) <= 0.0005 || fabs(entity->mZd) <= 0.0005)
        return;

    Vec3* centre = Vec3::newTemp(pos.x + 0.5, pos.y + 0.5, pos.z + 0.5);
    Vec3* normal = entity->getPos(0.0f)->subtract(centre)->normalize();
    Vec3* motion = Vec3::newTemp(entity->mXd, entity->mYd, entity->mZd);
    Vec3* bounced = motion->subtract(normal->scale(motion->dot(normal))->scale(2.0));
    entity->mXd = bounced->x;
    entity->mYd = bounced->y;
    entity->mZd = bounced->z;

    bell->ring(state->getValue(FACING), level, true);
}

bool BellBlock::canSurvive(Level* level, const BlockPos& pos, const BlockState* state)
{
    return canSurviveAs(state, level, pos);
}

EPistonPushReaction BellBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

void BellBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(SIDE_TEXTURE);
    mTopIcon = iconRegister->registerIcon(TOP_TEXTURE);
    mBottomIcon = iconRegister->registerIcon(BOTTOM_TEXTURE);
}

std::wstring BellBlock::getTileItemIconName()
{
    return L"bell";
}

TextureAtlasSprite* BellBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mTopIcon;
    if (direction == Direction::DOWN)
        return mBottomIcon;
    if (direction == Direction::EAST)
        return Blocks::planks->getTexture(direction, Blocks::planks->getBlockState(5));
    if (direction == Direction::WEST)
        return Blocks::stone->getTexture(direction, Blocks::stone->defaultBlockState());
    return mIcon;
}

BlockStateDefinition* BellBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING, ATTACHMENT};
    return new BlockStateDefinition(this, properties, 2);
}

boost::shared_ptr<BlockEntity> BellBlock::newBlockEntity(Level*, int)
{
    return boost::shared_ptr<BlockEntity>(new BellBlockEntity());
}

bool BellBlock::canSurviveAs(const BlockState* state, Level* level, const BlockPos& pos)
{
    const Direction* facing = state->getValue(FACING);
    switch (state->getValue(ATTACHMENT))
    {
    case ATTACHMENT_FLOOR:
    {
        const BlockState* below = level->getBlockState(pos.below());
        return below->getBlock()->canProvideSupport(below, Direction::UP, BLOCK_SUPPORT_ANY);
    }
    case ATTACHMENT_CEILING:
    {
        const BlockState* above = level->getBlockState(pos.above());
        Block* block = above->getBlock();
        if (block->canHoldHangingBlock(above))
            return true;
        if (block == Blocks::hopper && above->getValue(HopperBlock::FACING) == Direction::DOWN)
            return true;
        return block->canProvideSupport(above, Direction::DOWN, BLOCK_SUPPORT_ANY);
    }
    case ATTACHMENT_SINGLE_WALL:
        return providesSupportAsDataZero(level, pos.relative(facing->getOpposite()), facing);
    default:
    {
        if (!providesSupportAsDataZero(level, pos.relative(facing->getOpposite()), facing))
            return false;
        const BlockState* front = level->getBlockState(pos.relative(facing));
        return front->getBlock()->canProvideSupport(front, facing->getOpposite(), BLOCK_SUPPORT_ANY);
    }
    }
}

bool BellBlock::canRingFrom(const BlockState* state, const Direction* playerDirection)
{
    int attachment = state->getValue(ATTACHMENT);
    if (attachment == ATTACHMENT_CEILING)
        return true;
    bool facingNorthSouth = isNorthSouth(state->getValue(FACING));
    bool playerNorthSouth = isNorthSouth(playerDirection);
    bool playerEastWest = playerDirection == Direction::EAST || playerDirection == Direction::WEST;
    if (attachment == ATTACHMENT_FLOOR)
        return facingNorthSouth ? playerNorthSouth : playerEastWest;
    return facingNorthSouth ? playerEastWest : playerNorthSouth;
}

boost::shared_ptr<BellBlockEntity> BellBlock::getBell(Level* level, const BlockPos& pos)
{
    boost::shared_ptr<BlockEntity> entity = level->getBlockEntity(pos);
    if (entity == NULL || entity->GetType() != BlockEntityType::BELL)
        return boost::shared_ptr<BellBlockEntity>();
    return boost::static_pointer_cast<BellBlockEntity>(entity);
}

#ifdef MINECRAFT_PC
void BellBlock::onProjectileHit(Level* level, const BlockPos& pos)
{
    const BlockState* state = level->getBlockState(pos);
    boost::shared_ptr<BellBlockEntity> bell = getBell(level, pos);
    if (bell != NULL)
    {
        bell->ring(state->getValue(FACING), level, true);
    }
}

bool BellBlock::isProjectileSensitive()
{
    return true;
}
#endif
