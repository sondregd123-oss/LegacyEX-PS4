#include "game/world/block/GrindstoneBlock.hpp"

#include "game/client/audio/SoundType.hpp"
#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/ui/GrindstoneMenu.hpp"
#include "game/util/AABB.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

DirectionProperty* GrindstoneBlock::FACING = NULL;
AbstractProperty<int>* GrindstoneBlock::ATTACHMENT_TYPE =
    static_cast<AbstractProperty<int>*>(IntegerProperty::create(L"attachment_type", 0, 2));

static const AABB* WALL_NORTH_SOUTH_SHAPE = AABB::newPermanent(0.125, 0.125, 0.0, 0.875, 0.875, 1.0);
static const AABB* WALL_EAST_WEST_SHAPE = AABB::newPermanent(0.0, 0.125, 0.125, 1.0, 0.875, 0.875);
static const AABB* UPRIGHT_SHAPE = AABB::newPermanent(0.125, 0.0, 0.125, 0.875, 1.0, 0.875);

GrindstoneBlock::GrindstoneBlock() : Block(Material::STONE)
{
    FACING = HorizontalDirectionalBlock::FACING;
    DerivedInit();
    mFullBlock = false;
    registerDefaultState(mStateDefinition->any()
                             ->setValue(FACING, Direction::NORTH)
                             ->setValue(ATTACHMENT_TYPE, static_cast<int>(ATTACHMENT_FLOOR)));
    mRoundIcon = NULL;
    mPivotIcon = NULL;
    mLegIcon = NULL;
}

unsigned int GrindstoneBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((tooltipData.m_bUseBlock || tooltipData.m_bUseItemOnBlock) && tooltipData.m_bCanPlace)
        return IDS_TOOLTIPS_USE;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* GrindstoneBlock::getBlockState(int data)
{
    return defaultBlockState()
        ->setValue(FACING, Direction::from2DDataValue(data))
        ->setValue(ATTACHMENT_TYPE, (data >> 2) & 3);
}

int GrindstoneBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(FACING)->get2DDataValue() | (state->getValue(ATTACHMENT_TYPE) << 2);
}

bool GrindstoneBlock::isCubeShaped(const BlockState*)
{
    return false;
}

EBlockRenderShape GrindstoneBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_GRINDSTONE;
}

bool GrindstoneBlock::canContainLiquid(const BlockState*) const
{
    return true;
}

const AABB* GrindstoneBlock::getShape(const BlockState* state, LevelSource*, const BlockPos&)
{
    if (state->getValue(ATTACHMENT_TYPE) != ATTACHMENT_WALL)
        return UPRIGHT_SHAPE;
    const Direction* facing = state->getValue(FACING);
    if (facing == Direction::NORTH || facing == Direction::SOUTH)
        return WALL_NORTH_SOUTH_SHAPE;
    if (facing == Direction::WEST || facing == Direction::EAST)
        return WALL_EAST_WEST_SHAPE;
    return UPRIGHT_SHAPE;
}

bool GrindstoneBlock::shouldRenderFace(const BlockState*, LevelSource*, const BlockPos&, const Direction*)
{
    return true;
}

EBlockFaceShape GrindstoneBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&, const Direction*)
{
    return BLOCK_FACE_UNDEFINED;
}

bool GrindstoneBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void GrindstoneBlock::neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block*,
                                      const BlockPos&)
{
    if (canSurvive(level, pos, state))
        return;
    popResource(level, pos, getSilkTouchItemInstance(state));
    level->setBlock(pos, Blocks::air->defaultBlockState(), 3, false);
}

bool GrindstoneBlock::TestUse()
{
    return true;
}

bool GrindstoneBlock::use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                          InteractionHand::EInteractionHand, const Direction*, float, float, float, bool clientSide)
{
    if (clientSide)
        return false;
    if (level->mIsClientSide)
        return true;
    Grindstone grindstone(level, pos);
    player->startBlockInteraction(grindstone);
    return true;
}

const BlockState* GrindstoneBlock::getStateForPlacement(Level*, const BlockPos&, const Direction* direction, float,
                                                        float, float, int, boost::shared_ptr<LivingEntity> placer)
{
    const Direction* facing = direction;
    if (direction == Direction::UP || direction == Direction::DOWN)
        facing = placer->getDirection()->getOpposite();
    int attachment = ATTACHMENT_WALL;
    if (direction == Direction::UP)
        attachment = ATTACHMENT_FLOOR;
    else if (direction == Direction::DOWN)
        attachment = ATTACHMENT_CEILING;
    return defaultBlockState()->setValue(FACING, facing)->setValue(ATTACHMENT_TYPE, attachment);
}

bool GrindstoneBlock::canSurvive(Level* level, const BlockPos& pos, const BlockState* state)
{
    const Direction* facing = state->getValue(FACING);
    BlockPos holder;
    switch (state->getValue(ATTACHMENT_TYPE))
    {
    case ATTACHMENT_FLOOR:
        holder = pos.below();
        break;
    case ATTACHMENT_CEILING:
        holder = pos.above();
        break;
    case ATTACHMENT_WALL:
        if (facing == Direction::NORTH)
            holder = pos.south();
        else if (facing == Direction::SOUTH)
            holder = pos.north();
        else if (facing == Direction::EAST)
            holder = pos.west();
        else if (facing == Direction::WEST)
            holder = pos.east();
        else
            return true;
        break;
    default:
        return true;
    }
    return level->getBlockState(holder)->getBlock() != Blocks::air;
}

EPistonPushReaction GrindstoneBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_BLOCK;
}

void GrindstoneBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"grindstone_side");
    mRoundIcon = iconRegister->registerIcon(L"grindstone_round");
    mPivotIcon = iconRegister->registerIcon(L"grindstone_pivot");
    mLegIcon = iconRegister->registerIcon(L"log_big_oak");
}

TextureAtlasSprite* GrindstoneBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mRoundIcon;
    if (direction == Direction::DOWN)
        return mLegIcon;
    if (direction == Direction::NORTH)
        return mPivotIcon;
    return mIcon;
}

BlockStateDefinition* GrindstoneBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING, ATTACHMENT_TYPE};
    return new BlockStateDefinition(this, properties, 2);
}

GrindstoneBlock::Grindstone::Grindstone(Level* level, const BlockPos& pos) : InteractionObject()
{
    mLevel = level;
    mBlockPos = pos;
}

AbstractContainerMenu* GrindstoneBlock::Grindstone::createMenu(boost::shared_ptr<Inventory> inventory,
                                                               boost::shared_ptr<Player> player)
{
    return new GrindstoneMenu(inventory, mLevel, mBlockPos, player);
}

int GrindstoneBlock::Grindstone::getTypeId(bool)
{
    return ClientboundContainerOpenPacket::GRINDSTONE;
}

std::wstring GrindstoneBlock::Grindstone::getName()
{
    return L"grindstone";
}

std::wstring GrindstoneBlock::Grindstone::getCustomName()
{
    return L"";
}

bool GrindstoneBlock::Grindstone::hasCustomName()
{
    return false;
}

std::wstring GrindstoneBlock::Grindstone::getDisplayName()
{
    return L"";
}
