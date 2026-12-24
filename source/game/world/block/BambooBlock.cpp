#include "game/world/block/BambooBlock.hpp"

#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemId.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/GrassBlock.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/MyceliumBlock.hpp"
#include "game/world/block/SandBlock.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/MultiPlayerLevel.hpp"

AbstractProperty<int>* BambooBlock::LEAF_SIZE = static_cast<AbstractProperty<int>*>(
    IntegerProperty::create(L"leaf_size", 0, 2));
AbstractProperty<int>* BambooBlock::THICKNESS = static_cast<AbstractProperty<int>*>(
    IntegerProperty::create(L"bamboo_thickness", 0, 1));

static const AABB* THIN_SHAPE = AABB::newPermanent(0.0, 0.0, 0.0, 0.125, 1.0, 0.125);
static const AABB* THICK_SHAPE = AABB::newPermanent(0.0, 0.0, 0.0, 0.1875, 1.0, 0.1875);

static const wchar_t* const BAMBOO_ICON_NAMES[4] = {L"bamboo_stem", L"bamboo_leaf_small", L"bamboo_leaf",
                                                     L"bamboo_singleleaf"};

BambooBlock::BambooBlock() : Block(Material::PLANT)
{
    for (int i = 0; i < 4; i++)
        mIcons[i] = NULL;
    DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue(LEAF_SIZE, 0)->setValue(THICKNESS, 0));
    setTicking(true);
}

unsigned int BambooBlock::getColumnSeed(const BlockPos& pos)
{
    unsigned int seed = (static_cast<unsigned int>(pos.x) * 0x2fc20fu) ^ (static_cast<unsigned int>(pos.z) * 0x6ebfff5u);
    return seed * (seed * 0x285b825u + 11u);
}

float BambooBlock::getOffsetX(unsigned int seed)
{
    return static_cast<float>(static_cast<int>(seed % 12 + 1)) * 0.0625f;
}

float BambooBlock::getOffsetZ(unsigned int seed)
{
    return static_cast<float>(static_cast<int>((seed >> 8) % 12 + 1)) * 0.0625f;
}

BlockStateDefinition* BambooBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {LEAF_SIZE, THICKNESS};
    return new BlockStateDefinition(this, properties, 2);
}

const BlockState* BambooBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(LEAF_SIZE, data & 3)->setValue(THICKNESS, (data >> 3) & 1);
}

int BambooBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    int leafSize = state->getValue(LEAF_SIZE);
    int data = leafSize == 1 ? 1 : (leafSize == 2 ? 2 : 0);
    if (state->getValue(THICKNESS) == 1)
        data |= 8;
    return data;
}

unsigned int BambooBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if (Item::getId(tooltipData.m_pItemInstance->getItem()) == ItemId::DYE
        && tooltipData.m_eInteractionResult != InteractionResult::eInteractionResult_Fail
        && tooltipData.m_pItemInstance->getAuxValue() == 15
        && isValidBonemealTarget(tooltipData.m_pLevel, tooltipData.m_blockPos,
                                 tooltipData.m_pBlockState, true))
        return IDS_TOOLTIPS_GROW;
    return Block::GetInteractTooltip(tooltipData);
}

bool BambooBlock::isCubeShaped(const BlockState*)
{
    return false;
}

EBlockRenderShape BambooBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_BAMBOO;
}

bool BambooBlock::isWaterBlocking() const
{
    return true;
}

bool BambooBlock::canContainLiquid(const BlockState*) const
{
    return false;
}

const AABB* BambooBlock::getShape(const BlockState* state, LevelSource*, const BlockPos& pos)
{
    unsigned int seed = getColumnSeed(pos);
    double offsetX = getOffsetX(seed);
    double offsetZ = getOffsetZ(seed);
    const AABB* shape = state->getValue(THICKNESS) == 1 ? THICK_SHAPE : THIN_SHAPE;
    return AABB::newTemp(shape->mMinX + offsetX, shape->mMinY, shape->mMinZ + offsetZ, shape->mMaxX + offsetX,
                         shape->mMaxY, shape->mMaxZ + offsetZ);
}

EBlockFaceShape BambooBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&, const Direction*)
{
    return BLOCK_FACE_UNDEFINED;
}

bool BambooBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void BambooBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random)
{
    if (!canSurvive(level, pos, state))
    {
        popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Items::bamboo)));
        level->setBlock(pos, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
    }
    if (level->getBlockId(pos.x, pos.y, pos.z) != Block::getId(Blocks::bamboo))
        return;
    if (level->getRawBrightness(pos.above()) < 9 || !level->isEmptyBlock(pos.above()) || random->nextInt(3) != 0)
        return;

    unsigned int height = 0;
    do
    {
        height++;
    } while (level->getBlock(pos.below(height)) == Blocks::bamboo);
    unsigned int seed = getColumnSeed(pos);
    if (height < (seed >> 24) % 5 + 12)
        level->setBlock(pos.above(), getGrowthState(level, pos.above()), Block::UPDATE_ALL, false);
}

void BambooBlock::neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block*, const BlockPos&)
{
    if (canSurvive(level, pos, state))
        return;
    popResource(level, pos, getSilkTouchItemInstance(state));
    level->setBlock(pos, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
}

void BambooBlock::onPlace(Level* level, const BlockPos& pos, const BlockState*)
{
    const BlockState* belowState = level->getBlockState(pos.below());
    if (belowState->getBlock() != this)
    {
        if (belowState->getBlock() == Blocks::bamboo_sapling)
            level->setBlock(pos.below(), defaultBlockState()->setValue(THICKNESS, 0), Block::UPDATE_ALL, false);
        return;
    }

    int belowThickness = belowState->getValue(THICKNESS);
    const BlockState* secondState = level->getBlockState(pos.below(2));
    if (secondState->getBlock() != Blocks::bamboo)
        return;
    int secondLeafSize = secondState->getValue(LEAF_SIZE);

    if (belowThickness == 0 && secondLeafSize == 0)
    {
        level->setBlock(pos.below(), defaultBlockState()->setValue(THICKNESS, 0)->setValue(LEAF_SIZE, 1),
                        Block::UPDATE_ALL, false);
        return;
    }

    const BlockState* thick = defaultBlockState()->setValue(THICKNESS, 1);
    const BlockState* belowNew = belowThickness != 0 ? thick->setValue(LEAF_SIZE, 2) : thick->setValue(LEAF_SIZE, 1);
    const BlockState* secondNew = belowThickness != 0 ? thick->setValue(LEAF_SIZE, 1) : thick;
    level->setBlock(pos.below(), belowNew, Block::UPDATE_ALL, false);
    level->setBlock(pos.below(2), secondNew, Block::UPDATE_ALL, false);
    if (level->getBlockState(pos.below(3))->getBlock() == this)
        level->setBlock(pos.below(3), thick, Block::UPDATE_ALL, false);
}

const BlockState* BambooBlock::getGrowthState(Level* level, const BlockPos& pos)
{
    Block* belowBlock = level->getBlock(pos.below());
    const BlockState* belowState = level->getBlockState(pos.below());
    if (belowBlock != Blocks::bamboo)
    {
        if (belowBlock == Blocks::bamboo_sapling)
            return Blocks::bamboo->defaultBlockState()->setValue(THICKNESS, 0)->setValue(LEAF_SIZE, 1);
        return Blocks::bamboo->defaultBlockState();
    }

    int belowThickness = belowState->getValue(THICKNESS);
    Block* secondBlock = level->getBlock(pos.below(2));
    const BlockState* secondState = level->getBlockState(pos.below(2));
    bool secondLeafless = true;
    if (secondBlock == Blocks::bamboo)
        secondLeafless = secondState->getValue(LEAF_SIZE) == 0;
    if (belowThickness == 0 && secondLeafless)
        return Blocks::bamboo->defaultBlockState()->setValue(THICKNESS, 0)->setValue(LEAF_SIZE, 1);
    return Blocks::bamboo->defaultBlockState()->setValue(THICKNESS, 1)->setValue(LEAF_SIZE, 2);
}

Item* BambooBlock::getResource(const BlockState*, Random*, int)
{
    return Items::bamboo;
}

bool BambooBlock::mayPlace(Level* level, const BlockPos& pos)
{
    if (level->getBlockState(pos)->getMaterial()->isLiquid())
        return false;
    Block* below = level->getBlockState(pos.below())->getBlock();
    if (below == Blocks::bamboo || below == Blocks::bamboo_sapling)
        return true;
    int belowId = Block::getId(below);
    return below == Blocks::grass || below == Blocks::dirt || below == Blocks::sand || below == Blocks::mycelium
           || below == Blocks::gravel || belowId == 31 || belowId == 175;
}

bool BambooBlock::canSurvive(Level* level, const BlockPos& pos, const BlockState*)
{
    return mayPlace(level, pos);
}

const BlockState* BambooBlock::getStateForPlacement(Level* level, const BlockPos& pos, const Direction*, float, float,
                                                    float, int, boost::shared_ptr<LivingEntity>)
{
    return getGrowthState(level, pos);
}

void BambooBlock::playerDestroy(Level* level, boost::shared_ptr<Player>, const BlockPos& pos, const BlockState* state,
                                boost::shared_ptr<BlockEntity>, not_null_ptr<ItemInstance>)
{
    if (!level->mIsClientSide)
        popResource(level, pos, getSilkTouchItemInstance(state));
}

bool BambooBlock::isSilkTouchable()
{
    return false;
}

not_null_ptr<ItemInstance> BambooBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Items::bamboo));
}

void BambooBlock::registerIcons(IconRegister* iconRegister)
{
    for (int i = 0; i < 4; i++)
        mIcons[i] = iconRegister->registerIcon(BAMBOO_ICON_NAMES[i]);
}

std::wstring BambooBlock::getTileItemIconName()
{
    return L"bamboo";
}

TextureAtlasSprite* BambooBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mIcons[1];
    if (direction == Direction::NORTH)
        return mIcons[2];
    if (direction == Direction::SOUTH)
        return mIcons[3];
    return mIcons[0];
}

bool BambooBlock::findGrowthPosition(Level* level, const BlockPos& pos, BlockPos& growthPos)
{
    unsigned int seed = getColumnSeed(pos);
    int bamboo = Block::getId(Blocks::bamboo);
    int bottom = pos.y;
    if (pos.y >= 2)
    {
        int y = pos.y;
        do
        {
            if (level->getBlockId(pos.x, y - 1, pos.z) != bamboo)
                break;
            y--;
            bottom = y;
        } while (y >= 2);
    }
    int top = pos.y;
    while (top + 1 < level->getMaxBuildHeight() && level->getBlockId(pos.x, top + 1, pos.z) == bamboo)
        top++;
    if (static_cast<int>(seed >> 24) % 5 + bottom + 12 - top < 2)
        return false;
    growthPos = BlockPos(pos.x, top + 1, pos.z);
    return level->isEmptyBlock(growthPos);
}

bool BambooBlock::isValidBonemealTarget(Level* level, const BlockPos& pos, const BlockState*, bool)
{
    BlockPos growthPos(pos);
    return findGrowthPosition(level, pos, growthPos);
}

bool BambooBlock::isBonemealSuccess(Level*, Random*, const BlockPos&, const BlockState*)
{
    return true;
}

void BambooBlock::performBonemeal(Level* level, Random*, const BlockPos& pos, const BlockState*)
{
    BlockPos growthPos(pos);
    if (findGrowthPosition(level, pos, growthPos))
        level->setBlock(growthPos, getGrowthState(level, growthPos), Block::UPDATE_ALL, false);
}
