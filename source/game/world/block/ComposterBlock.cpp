#include "game/world/block/ComposterBlock.hpp"
#include "game/world/block/Blocks.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/item/Container.hpp"
#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/Mth.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelEvent.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

AbstractProperty<int>* ComposterBlock::LEVEL = static_cast<AbstractProperty<int>*>(
    IntegerProperty::create(L"level", 0, 8));

const wchar_t* const ComposterBlock::TEXTURE_COMPOST = L"compost";
const wchar_t* const ComposterBlock::TEXTURE_COMPOST_READY = L"compost_ready";
const wchar_t* const ComposterBlock::TEXTURE_TOP = L"composter_top";
const wchar_t* const ComposterBlock::TEXTURE_SIDE = L"composter_side";
const wchar_t* const ComposterBlock::TEXTURE_BOTTOM = L"composter_bottom";

static const double WALL = 0.125;
static const AABB* WALL_NORTH = AABB::newPermanent(0.0, 0.0, 0.0, 1.0, 1.0, WALL);
static const AABB* WALL_SOUTH = AABB::newPermanent(0.0, 0.0, 1.0 - WALL, 1.0, 1.0, 1.0);
static const AABB* WALL_EAST = AABB::newPermanent(1.0 - WALL, 0.0, 0.0, 1.0, 1.0, 1.0);
static const AABB* WALL_WEST = AABB::newPermanent(0.0, 0.0, 0.0, WALL, 1.0, 1.0);

namespace
{
struct Compostable
{
    Block* block;
    Item* item;
    int auxValue;
    int chance;
};

std::vector<Compostable>& getCompostables()
{
    static std::vector<Compostable> compostables;
    if (!compostables.empty())
        return compostables;

    struct BlockEntry
    {
        Block* block;
        int chance;
    };
    struct ItemEntry
    {
        Item* item;
        int auxValue;
        int chance;
    };
    const BlockEntry blocks30[] = {{Blocks::leaves, 30}, {Blocks::leaves2, 30}, {Blocks::sapling, 30},
                                   {Blocks::sea_grass, 30}, {Blocks::grass, 30}};
    const ItemEntry items30[] = {{Items::kelp, 0, 30},        {Items::driedKelp, 0, 30},  {Items::beetrootSeeds, 0, 30},
                                 {Items::melonSeeds, 0, 30},  {Items::pumpkinSeeds, 0, 30}, {Items::wheatSeeds, 0, 30}};
    const BlockEntry blocks50[] = {{Blocks::dried_kelp_block, 50}, {Blocks::tallgrass, 50}, {Blocks::cactus, 50},
                                   {Blocks::vine, 50}};
    const ItemEntry items50[] = {{Items::melon, 0, 50}, {Items::reeds, 0, 50}};
    const BlockEntry blocks65[] = {{Blocks::sea_pickle, 65},     {Blocks::waterlily, 65},     {Blocks::pumpkin, 65},
                                   {Blocks::carved_pumpkin, 65}, {Blocks::melon_block, 65},   {Blocks::red_mushroom, 65},
                                   {Blocks::brown_mushroom, 65}, {Blocks::cocoa, 65},         {Blocks::red_flower, 65},
                                   {Blocks::yellow_flower, 65},  {Blocks::double_plant, 65}};
    const ItemEntry items65[] = {{Items::dye, 3, 65},   {Items::carrot, 0, 65},  {Items::potato, 0, 65},
                                 {Items::wheat, 0, 65}, {Items::beetroot, 0, 65}, {Items::apple, 0, 65}};
    const BlockEntry blocks85[] = {{Blocks::hay_block, 85}, {Blocks::brown_mushroom_block, 85},
                                   {Blocks::red_mushroom_block, 85}};
    const ItemEntry items85[] = {{Items::bread, 0, 85}, {Items::bakedPotato, 0, 85}, {Items::cookie, 0, 85}};
    const ItemEntry items100[] = {{Items::cake, 0, 100}, {Items::pumpkinPie, 0, 100}};

    const BlockEntry* blockLists[] = {blocks30, blocks50, blocks65, blocks85};
    const int blockCounts[] = {5, 4, 11, 3};
    const ItemEntry* itemLists[] = {items30, items50, items65, items85, items100};
    const int itemCounts[] = {6, 2, 6, 3, 2};
    for (int list = 0; list < 5; ++list)
    {
        if (list < 4)
        {
            for (int i = 0; i < blockCounts[list]; ++i)
            {
                Compostable entry = {blockLists[list][i].block, NULL, 0, blockLists[list][i].chance};
                compostables.push_back(entry);
            }
        }
        for (int i = 0; i < itemCounts[list]; ++i)
        {
            Compostable entry = {NULL, itemLists[list][i].item, itemLists[list][i].auxValue,
                                 itemLists[list][i].chance};
            compostables.push_back(entry);
        }
    }
    return compostables;
}
}

ComposterBlock::ComposterBlock() : Block(Material::WOOD)
{
    DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue(LEVEL, 0));
    mCompostIcon = NULL;
    mCompostReadyIcon = NULL;
    mTopIcon = NULL;
    mSideIcon = NULL;
    mBottomIcon = NULL;
}

bool ComposterBlock::canProvideSupport(const BlockState*, const Direction* direction, EBlockSupportType supportType)
{
    return direction == Direction::UP && (supportType == BLOCK_SUPPORT_EDGE || supportType == BLOCK_SUPPORT_ANY);
}

unsigned int ComposterBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    int level = tooltipData.m_pBlockState->getValue(LEVEL);
    int chance = getChance(tooltipData.m_pItemInstance);
    if (chance > 0 && level < 7)
        return IDS_TOOLTIPS_FILL;
    if (level == 8)
        return IDS_TOOLTIPS_COLLECT;
    return static_cast<unsigned int>(-1);
}

const BlockState* ComposterBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(LEVEL, data % 9);
}

int ComposterBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(LEVEL);
}

bool ComposterBlock::isCubeShaped(const BlockState*)
{
    return false;
}

bool ComposterBlock::isPathfindable(LevelSource*, const BlockPos&)
{
    return false;
}

EBlockRenderShape ComposterBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_COMPOSTER;
}

const AABB* ComposterBlock::getShape(const BlockState*, LevelSource*, const BlockPos&)
{
    return FULL_BLOCK_SHAPE;
}

EBlockFaceShape ComposterBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&,
                                                  const Direction* direction)
{
    if (direction == Direction::UP)
        return BLOCK_FACE_BOWL;
    if (direction == Direction::DOWN)
        return BLOCK_FACE_UNDEFINED;
    return BLOCK_FACE_SOLID;
}

void ComposterBlock::addCollisionAABBs(const BlockState* state, Level*, const BlockPos& pos, const AABB* entityBox,
                                       std::vector<AABB*>* collidingBoxes, boost::shared_ptr<Entity>, bool)
{
    int level = state->getValue(LEVEL);
    double floorTop = 0.125;
    if (level != 0)
    {
        floorTop = 0.9375;
        if (level != 8)
            floorTop = (double)(((float)level + (float)level + -1.0f + 2.0f) * 0.0625f);
    }
    AABB floor(0.0, 0.0, 0.0, 1.0, floorTop, 1.0);
    addCollisionAABB(pos, entityBox, collidingBoxes, &floor);
    addCollisionAABB(pos, entityBox, collidingBoxes, WALL_WEST);
    addCollisionAABB(pos, entityBox, collidingBoxes, WALL_NORTH);
    addCollisionAABB(pos, entityBox, collidingBoxes, WALL_EAST);
    addCollisionAABB(pos, entityBox, collidingBoxes, WALL_SOUTH);
}

bool ComposterBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void ComposterBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random*)
{
    if (level->getBlockState(pos)->getBlock() != Blocks::composter || state->getValue(LEVEL) != 7)
        return;
    level->setBlock(pos, Blocks::composter->defaultBlockState()->setValue(LEVEL, 8), Block::UPDATE_CLIENTS, false);
    level->updateNeighbourForOutputSignal(pos, this);
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::COMPOSTER_READY, SoundSource::eSoundSource_Blocks,
                     1.0f, 1.0f, 16.0f);
}

void ComposterBlock::onPlace(Level* level, const BlockPos& pos, const BlockState* state)
{
    Block* block = level->getBlockState(pos)->getBlock();
    if (block == Blocks::composter && state->getValue(LEVEL) == 7)
        level->addToTickNextTick(pos, block, 20);
}

void ComposterBlock::onRemove(Level* level, const BlockPos& pos, const BlockState* state)
{
    if (level->mIsClientSide || state->getBlock() != Blocks::composter)
        return;
    if (state->getValue(LEVEL) == 8)
        popResource(level, pos);
}

bool ComposterBlock::TestUse()
{
    return false;
}

bool ComposterBlock::use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                         InteractionHand::EInteractionHand hand, const Direction*, float, float, float, bool)
{
    if (level->mIsClientSide)
        return true;
    Block* block = level->getBlockState(pos)->getBlock();
    if (block != Blocks::composter)
        return true;

    int composterLevel = state->getValue(LEVEL);
    if (composterLevel == 8)
    {
        popResource(level, pos);
        empty(level, block, pos);
        return true;
    }
    if (composterLevel < 7)
    {
        not_null_ptr<ItemInstance> item = player->getItemInHand(hand);
        if (insertItem(item, level, block, pos, state))
        {
            level->levelEvent(LevelEvent::PARTICLES_PLANT_GROWTH, pos, 0);
            if (!player->mAbilities.mInstabuild)
                item->shrink(1);
        }
    }
    return true;
}

EPistonPushReaction ComposterBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

bool ComposterBlock::hasAnalogOutputSignal(const BlockState*)
{
    return true;
}

int ComposterBlock::getAnalogOutputSignal(const BlockState* state, Level*, const BlockPos&)
{
    return state->getValue(LEVEL);
}

void ComposterBlock::registerIcons(IconRegister* iconRegister)
{
    mCompostIcon = iconRegister->registerIcon(TEXTURE_COMPOST);
    mCompostReadyIcon = iconRegister->registerIcon(TEXTURE_COMPOST_READY);
    mTopIcon = iconRegister->registerIcon(TEXTURE_TOP);
    mSideIcon = iconRegister->registerIcon(TEXTURE_SIDE);
    mBottomIcon = iconRegister->registerIcon(TEXTURE_BOTTOM);
}

TextureAtlasSprite* ComposterBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mTopIcon;
    if (direction == Direction::DOWN)
        return mBottomIcon;
    return mIcon;
}

BlockStateDefinition* ComposterBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {LEVEL};
    return new BlockStateDefinition(this, properties, 1);
}

TextureAtlasSprite* ComposterBlock::getTexture(const std::wstring& name)
{
    ComposterBlock* composter = static_cast<ComposterBlock*>(Blocks::composter);
    if (name == TEXTURE_COMPOST)
        return composter->mCompostIcon;
    if (name == TEXTURE_COMPOST_READY)
        return composter->mCompostReadyIcon;
    if (name == TEXTURE_TOP)
        return composter->mTopIcon;
    if (name == TEXTURE_SIDE)
        return composter->mSideIcon;
    if (name == TEXTURE_BOTTOM)
        return composter->mBottomIcon;
    return NULL;
}

ComposterBlock* ComposterBlock::getComposter(Level* level, const BlockPos& pos)
{
    Block* block = level->getBlockState(pos)->getBlock();
    if (block != Blocks::composter)
        return NULL;
    return static_cast<ComposterBlock*>(block);
}

bool ComposterBlock::insertItem(not_null_ptr<ItemInstance> item, Level* level, Block* block, const BlockPos& pos,
                                const BlockState* state)
{
    if (block != Blocks::composter || item->isEmpty())
        return false;
    int composterLevel = state->getValue(LEVEL);
    int chance = getChance(item);
    if (composterLevel > 6 || chance <= 0)
        return false;

    if (composterLevel != 0 && level->mRandom->nextInt(100) > chance)
    {
        level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::COMPOSTER_FILL,
                         SoundSource::eSoundSource_Blocks, 1.0f, 1.0f, 16.0f);
        return true;
    }

    int newLevel = Mth::clamp(composterLevel + 1, 0, 8);
    level->setBlock(pos, Blocks::composter->defaultBlockState()->setValue(LEVEL, newLevel), Block::UPDATE_CLIENTS,
                    false);
    level->updateNeighbourForOutputSignal(pos, level->getBlockState(pos)->getBlock());
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::COMPOSTER_FILL_SUCCESS,
                     SoundSource::eSoundSource_Blocks, 1.0f, 1.0f, 16.0f);
    if (composterLevel + 1 == 7)
        level->addToTickNextTick(pos, level->getBlockState(pos)->getBlock(), 20);
    return true;
}

not_null_ptr<ItemInstance> ComposterBlock::extractItem(Level* level, Block* block, const BlockPos& pos,
                                                        const BlockState* state)
{
    if (block != Blocks::composter || state->getValue(LEVEL) != 8)
        return ItemInstance::EMPTY;
    empty(level, block, pos);
    return new ItemInstance(Items::dye, 1, 15);
}

bool ComposterBlock::insertFromContainer(Container* container, int slot, not_null_ptr<ItemInstance> item,
                                         Level* level, Block* block, const BlockPos& pos, const BlockState* state)
{
    if (!insertItem(item, level, block, pos, state))
        return false;
    not_null_ptr<ItemInstance> remaining = item->copy();
    remaining->shrink(1);
    container->setItem(slot, remaining);
    return true;
}

int ComposterBlock::getChance(not_null_ptr<ItemInstance> item)
{
    Item* itemType = item->getItem();
    Block* block = Item::isItemABlock(Item::getId(itemType)) ? Block::byItem(itemType) : NULL;
    std::vector<Compostable>& compostables = getCompostables();
    for (size_t i = 0; i < compostables.size(); ++i)
    {
        const Compostable& entry = compostables[i];
        if (block != NULL)
        {
            if (entry.block == block)
                return entry.chance;
        }
        else if (entry.item != NULL && entry.item == itemType && entry.auxValue == item->getAuxValue())
        {
            return entry.chance;
        }
    }
    return 0;
}

void ComposterBlock::popResource(Level* level, const BlockPos& pos)
{
    double x = level->mRandom->nextDouble() * 0.7 + (double)pos.x + 0.15;
    double y = level->mRandom->nextDouble() * 0.7 + (double)pos.y + 0.06 + 0.6;
    double z = level->mRandom->nextDouble() * 0.7 + (double)pos.z + 0.15;
    boost::shared_ptr<ItemEntity> itemEntity(new ItemEntity(level, x, y, z, new ItemInstance(Items::dye, 1, 15)));
    level->addEntity(itemEntity);
}

void ComposterBlock::empty(Level* level, Block* block, const BlockPos& pos)
{
    if (block != Blocks::composter)
        return;
    level->setBlock(pos, Blocks::composter->defaultBlockState()->setValue(LEVEL, 0), Block::UPDATE_CLIENTS, false);
    level->updateNeighbourForOutputSignal(pos, level->getBlockState(pos)->getBlock());
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::COMPOSTER_EMPTY, SoundSource::eSoundSource_Blocks,
                     1.0f, 1.0f, 16.0f);
}
