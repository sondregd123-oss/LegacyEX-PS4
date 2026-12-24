#include "game/world/block/LanternBlock.hpp"
#include "game/world/block/Blocks.hpp"

#include "game/core/Direction.hpp"
#include "game/core/FoodConstants.hpp"
#include "game/core/IconRegister.hpp"
#include "game/world/generation/Player.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/AABB.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HalfSlabBlock.hpp"
#include "game/world/block/HopperBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"

AbstractProperty<bool>* LanternBlock::HANGING = static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"hanging"));

static const AABB* LANTERN_HANGING_SHAPE = AABB::newPermanent(0.3125, 0.125, 0.3125, 0.6875, 0.625, 0.6875);
static const AABB* LANTERN_SHAPE = AABB::newPermanent(0.3125, 0.0, 0.3125, 0.6875, 0.5, 0.6875);

static const wchar_t* const LANTERN_TEXTURE = L"lantern";
static const wchar_t* const LANTERN_ITEM_TEXTURE = L"lantern_carried";

LanternBlock::LanternBlock() : Block(Material::METAL)
{
    Block::DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue<bool>(HANGING, false));
    mFullBlock = false;
    setLightEmission(1.0f);
}

const BlockState* LanternBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue<bool>(HANGING, data != 0);
}

int LanternBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(HANGING);
}

bool LanternBlock::isViewBlocking(const BlockState*)
{
    return false;
}

bool LanternBlock::isCubeShaped(const BlockState*)
{
    return false;
}

EBlockRenderShape LanternBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_LANTERN;
}

bool LanternBlock::isWaterBlocking() const
{
    return false;
}

bool LanternBlock::canContainLiquid(const BlockState*) const
{
    return false;
}

const AABB* LanternBlock::getShape(const BlockState* state, LevelSource*, const BlockPos&)
{
    if (state->getValue(HANGING))
        return LANTERN_HANGING_SHAPE;
    return LANTERN_SHAPE;
}

bool LanternBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void LanternBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random*)
{
    if (!canSurvive(level, pos, state))
    {
        level->getBlock(pos)->spawnResources(level, pos, defaultBlockState(), 0);
        level->removeBlock(pos);
    }
}

void LanternBlock::neighborChanged(const BlockState*, Level* level, const BlockPos& pos, Block*, const BlockPos&)
{
    if (!canSurvive(level, pos, level->getBlockState(pos)))
        level->addToTickNextTick(pos, this, 0);
}

Item* LanternBlock::getResource(const BlockState*, Random*, int)
{
    return Item::byBlock(Blocks::lantern);
}

int LanternBlock::getRenderLayer()
{
    return 0;
}

bool LanternBlock::mayPlace(Level* level, const BlockPos& pos)
{
    const BlockState* below = level->getBlockState(pos.below());
    if (!below->getBlock()->canProvideSupport(below, Direction::UP, BLOCK_SUPPORT_CENTER) && !canHang(level, pos))
        return false;
    return !level->getLiquidBlock(pos)->mMaterial->isLiquid();
}

const BlockState* LanternBlock::getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                     float, float, float, int, boost::shared_ptr<LivingEntity>)
{
    bool hangs = canHang(level, pos);
    const BlockState* below = level->getBlockState(pos.below());
    bool stands = below->getBlock()->canProvideSupport(below, Direction::UP, BLOCK_SUPPORT_CENTER);
    bool hanging = (hangs && direction == Direction::DOWN) || !stands;
    return defaultBlockState()->setValue<bool>(HANGING, hanging);
}

bool LanternBlock::waterSpreadCausesSpawn()
{
    return true;
}

void LanternBlock::playerDestroy(Level*, boost::shared_ptr<Player> player, const BlockPos&, const BlockState*,
                                 boost::shared_ptr<BlockEntity>, not_null_ptr<ItemInstance>)
{
    player->causeFoodExhaustion(FoodConstants::ExhaustionMine());
}

bool LanternBlock::isSilkTouchable()
{
    return false;
}

not_null_ptr<ItemInstance> LanternBlock::getSilkTouchItemInstance(const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::lantern)));
}

bool LanternBlock::canSurvive(Level* level, const BlockPos& pos, const BlockState*)
{
    const BlockState* state = level->getBlockState(pos);
    if (state->getValue(HANGING))
        return canHang(level, pos);
    const BlockState* below = level->getBlockState(pos.below());
    return below->getBlock()->canProvideSupport(below, Direction::UP, BLOCK_SUPPORT_CENTER);
}

EPistonPushReaction LanternBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

not_null_ptr<ItemInstance> LanternBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState* state)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Blocks::lantern, 1, convertBlockStateToLegacyData(state)));
}

bool LanternBlock::playerWillDestroy(Level* level, const BlockPos& pos, const BlockState* state,
                                     boost::shared_ptr<Player> player)
{
    if (!level->mIsClientSide && !player->mAbilities.mInstabuild)
        spawnResources(level, pos, level->getBlockState(pos), 0);
    return Block::playerWillDestroy(level, pos, state, player);
}

void LanternBlock::registerIcons(IconRegister* iconRegister)
{
    mLanternIcon = iconRegister->registerIcon(LANTERN_TEXTURE);
}

std::wstring LanternBlock::getTileItemIconName()
{
    return LANTERN_ITEM_TEXTURE;
}

TextureAtlasSprite* LanternBlock::getTexture(const Direction*, const BlockState*)
{
    return mLanternIcon;
}

BlockStateDefinition* LanternBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {HANGING};
    return new BlockStateDefinition(this, properties, 1);
}

bool LanternBlock::canHang(Level* level, const BlockPos& pos)
{
    BlockPos above = pos.above();
    const BlockState* aboveState = level->getBlockState(above);
    if (aboveState->getBlock()->canProvideSupport(aboveState, Direction::DOWN, BLOCK_SUPPORT_CENTER))
        return true;

    Block* block = level->getBlock(above);
    aboveState = level->getBlockState(above);
    if (block->canHoldHangingBlock(aboveState))
        return true;
    if (block == Blocks::hopper && aboveState->getValue(HopperBlock::FACING) == Direction::DOWN)
        return true;
    return HalfSlabBlock::isHalfSlab(block)
           && HalfSlabBlock::isBottomSlab(block->convertBlockStateToLegacyData(aboveState));
}
