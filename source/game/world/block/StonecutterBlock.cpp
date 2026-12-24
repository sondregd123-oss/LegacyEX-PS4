#include "game/world/block/StonecutterBlock.hpp"

#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/Mirror.hpp"
#include "game/core/Rotation.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Recipes.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/ui/CraftingMenu.hpp"
#include "game/util/AABB.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HalfSlabBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/NewStoneSlabBlock.hpp"
#include "game/world/block/PrismarineBlock.hpp"
#include "game/world/block/PrismarineSlabBlock.hpp"
#include "game/world/block/PurpurSlabBlock.hpp"
#include "game/world/block/QuartzBlock.hpp"
#include "game/world/block/RedSandStoneBlock.hpp"
#include "game/world/block/SandStoneBlock.hpp"
#include "game/world/block/StoneBlock.hpp"
#include "game/world/block/StoneBrickBlock.hpp"
#include "game/world/block/StoneSlabBlock.hpp"
#include "game/world/block/WallBlock.hpp"
#include "game/world/generation/Player.hpp"

static const AABB* SHAPE = AABB::newPermanent(0.0, 0.0, 0.0, 1.0, 0.5625, 1.0);

StonecutterBlock::StonecutterBlock() : HorizontalDirectionalBlock(Material::STONE)
{
    DerivedInit();
    mTopIcon = NULL;
    mBottomIcon = NULL;
    mSawIcon = NULL;
    registerDefaultState(mStateDefinition->any()->setValue(FACING, Direction::NORTH));
}

bool StonecutterBlock::use(Level* level, const BlockPos& pos, const BlockState* state,
                           boost::shared_ptr<Player> player, InteractionHand::EInteractionHand hand,
                           const Direction* direction, float hitX, float hitY, float hitZ, bool clientSide)
{
    if (clientSide)
        return false;
    if (level->mIsClientSide)
        return true;
    Stonecutter stonecutter(level, pos);
    player->startBlockInteraction(stonecutter);
    return true;
}

TextureAtlasSprite* StonecutterBlock::getTexture(const Direction* direction, const BlockState* state)
{
    if (direction == Direction::UP)
        return mTopIcon;
    if (direction == Direction::DOWN)
        return mBottomIcon;
    if (direction == Direction::WEST || direction == Direction::EAST)
        return mSawIcon;
    return mIcon;
}

void StonecutterBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"stonecutter2_side");
    mTopIcon = iconRegister->registerIcon(L"stonecutter2_top");
    mBottomIcon = iconRegister->registerIcon(L"stonecutter2_bottom");
    mSawIcon = iconRegister->registerIcon(L"stonecutter2_saw");
}

BlockStateDefinition* StonecutterBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING};
    return new BlockStateDefinition(this, properties, 1);
}

const BlockState* StonecutterBlock::rotate(const BlockState* state, Rotation* rotation)
{
    return state->setValue(FACING, rotation->rotate(state->getValue(FACING)));
}

const BlockState* StonecutterBlock::mirror(const BlockState* state, Mirror* mirror)
{
    return state->rotate(mirror->getRotation(state->getValue(FACING)));
}

const BlockState* StonecutterBlock::getStateForPlacement(Level* level, const BlockPos& pos,
                                                         const Direction* direction, float hitX, float hitY,
                                                         float hitZ, int auxValue,
                                                         boost::shared_ptr<LivingEntity> placer)
{
    return defaultBlockState()->setValue(FACING, placer->getDirection()->getOpposite());
}

int StonecutterBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(FACING)->get2DDataValue();
}

const BlockState* StonecutterBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(FACING, Direction::from2DDataValue(data));
}

bool StonecutterBlock::isCubeShaped(const BlockState*)
{
    return false;
}

bool StonecutterBlock::isSolidRender(const BlockState*) const
{
    return false;
}

const AABB* StonecutterBlock::getShape(const BlockState*, LevelSource*, const BlockPos&)
{
    return SHAPE;
}

EBlockFaceShape StonecutterBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&,
                                                    const Direction* direction)
{
    return direction == Direction::DOWN ? BLOCK_FACE_SOLID : BLOCK_FACE_UNDEFINED;
}

unsigned int StonecutterBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((tooltipData.m_bUseBlock || tooltipData.m_bUseItemOnBlock) && tooltipData.m_bCanPlace)
        return IDS_TOOLTIPS_USE;
    return Block::GetInteractTooltip(tooltipData);
}

EBlockRenderShape StonecutterBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_STONECUTTER;
}

StonecutterBlock::Stonecutter::Stonecutter(Level* level, const BlockPos& pos) : InteractionObject()
{
    mLevel = level;
    mBlockPos = pos;
}

AbstractContainerMenu* StonecutterBlock::Stonecutter::createMenu(boost::shared_ptr<Inventory> inventory,
                                                                 boost::shared_ptr<Player> player)
{
    return new CraftingMenu(inventory, mLevel, mBlockPos);
}

int StonecutterBlock::Stonecutter::getTypeId(bool large)
{
    return ClientboundContainerOpenPacket::STONECUTTER;
}

std::wstring StonecutterBlock::Stonecutter::getName()
{
    return L"stonecutter2";
}

std::wstring StonecutterBlock::Stonecutter::getCustomName()
{
    return L"";
}

bool StonecutterBlock::Stonecutter::hasCustomName()
{
    return false;
}

std::wstring StonecutterBlock::Stonecutter::getDisplayName()
{
    return L"";
}

#ifdef MINECRAFT_PC
void StonecutterBlock::addCut(Recipes* recipes, ItemInstance* result, ItemInstance* ingredient)
{
    Recipe* recipe = recipes->addShapedRecipe(result, L"sczg", L"#", L'#', ingredient, L'S');
    recipe->mStonecutter = true;
}

void StonecutterBlock::addCut(Recipes* recipes, ItemInstance* result, Block* ingredient)
{
    Recipe* recipe = recipes->addShapedRecipe(result, L"sctg", L"#", L'#', ingredient, L'S');
    recipe->mStonecutter = true;
}

static ItemInstance* Stone(StoneBlock::Variant* variant)
{
    return new ItemInstance(Blocks::stone, 1, variant->getData());
}

static ItemInstance* Wall(WallBlock::Variant* variant)
{
    return new ItemInstance(Blocks::cobblestone_wall, 1, variant->getData());
}

void StonecutterBlock::addRecipes(Recipes* recipes)
{
    addCut(recipes, new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::ANDESITE->getData()),
           Stone(StoneBlock::Variant::ANDESITE));
    addCut(recipes, new ItemInstance(Blocks::andesite_stairs, 1), Stone(StoneBlock::Variant::ANDESITE));
    addCut(recipes, Wall(WallBlock::Variant::ANDESITE), Stone(StoneBlock::Variant::ANDESITE));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::BRICK->getData()),
           Blocks::brick_block);
    addCut(recipes, new ItemInstance(Blocks::brick_stairs, 1), Blocks::brick_block);
    addCut(recipes, Wall(WallBlock::Variant::BRICK), Blocks::brick_block);
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::COBBLESTONE->getData()),
           Blocks::cobblestone);
    addCut(recipes, new ItemInstance(Blocks::cobblestone_stairs, 1), Blocks::cobblestone);
    addCut(recipes, Wall(WallBlock::Variant::COBBLESTONE), Blocks::cobblestone);
    addCut(recipes, new ItemInstance(Blocks::prismarine_slab, 2, PrismarineBlock::Variant::DARK->getData()),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::DARK->getData()));
    addCut(recipes, new ItemInstance(Blocks::dark_prismarine_stairs, 1, 0),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::DARK->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::DIORITE->getData()),
           Stone(StoneBlock::Variant::DIORITE));
    addCut(recipes, new ItemInstance(Blocks::diorite_stairs, 1), Stone(StoneBlock::Variant::DIORITE));
    addCut(recipes, Wall(WallBlock::Variant::DIORITE), Stone(StoneBlock::Variant::DIORITE));
    addCut(recipes, new ItemInstance(Blocks::end_bricks, 1, 0), Blocks::end_stone);
    addCut(recipes, new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::END_STONE_BRICK->getData()),
           Blocks::end_stone);
    addCut(recipes, new ItemInstance(Blocks::end_brick_stairs, 1), Blocks::end_stone);
    addCut(recipes, Wall(WallBlock::Variant::END_STONE_BRICK), Blocks::end_stone);
    addCut(recipes, new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::END_STONE_BRICK->getData()),
           Blocks::end_bricks);
    addCut(recipes, new ItemInstance(Blocks::end_brick_stairs, 1), Blocks::end_bricks);
    addCut(recipes, Wall(WallBlock::Variant::END_STONE_BRICK), Blocks::end_bricks);
    addCut(recipes, new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::GRANITE->getData()),
           Stone(StoneBlock::Variant::GRANITE));
    addCut(recipes, new ItemInstance(Blocks::granite_stairs, 1), Stone(StoneBlock::Variant::GRANITE));
    addCut(recipes, Wall(WallBlock::Variant::GRANITE), Stone(StoneBlock::Variant::GRANITE));
    addCut(recipes,
           new ItemInstance(Blocks::prismarine_slab, 2, PrismarineSlabBlock::Variant::MOSSY_COBBLESTONE->getData()),
           new ItemInstance(Blocks::mossy_cobblestone, 1, 0));
    addCut(recipes, new ItemInstance(Blocks::mossy_cobblestone_stairs, 1), Blocks::mossy_cobblestone);
    addCut(recipes, Wall(WallBlock::Variant::MOSSY), Blocks::mossy_cobblestone);
    addCut(recipes,
           new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::MOSSY_STONE_BRICKS->getData()),
           new ItemInstance(Blocks::stonebrick, 1, StoneBrickBlock::Variant::MOSSY->getData()));
    addCut(recipes, new ItemInstance(Blocks::mossy_stone_brick_stairs, 1),
           new ItemInstance(Blocks::stonebrick, 1, StoneBrickBlock::Variant::MOSSY->getData()));
    addCut(recipes, Wall(WallBlock::Variant::MOSSY_STONE_BRICK),
           new ItemInstance(Blocks::stonebrick, 1, StoneBrickBlock::Variant::MOSSY->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::NETHERBRICK->getData()),
           Blocks::nether_brick);
    addCut(recipes, new ItemInstance(Blocks::nether_brick_stairs, 1), Blocks::nether_brick);
    addCut(recipes, Wall(WallBlock::Variant::NETHER_BRICK), Blocks::nether_brick);

    addCut(recipes, Stone(StoneBlock::Variant::SMOOTH_ANDESITE), Stone(StoneBlock::Variant::ANDESITE));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::POLISHED_ANDESITE->getData()),
           Stone(StoneBlock::Variant::SMOOTH_ANDESITE));
    addCut(recipes, new ItemInstance(Blocks::smooth_andesite_stairs, 1), Stone(StoneBlock::Variant::SMOOTH_ANDESITE));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::POLISHED_ANDESITE->getData()),
           Stone(StoneBlock::Variant::ANDESITE));
    addCut(recipes, new ItemInstance(Blocks::smooth_andesite_stairs, 1), Stone(StoneBlock::Variant::ANDESITE));
    addCut(recipes, Stone(StoneBlock::Variant::SMOOTH_DIORITE), Stone(StoneBlock::Variant::DIORITE));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::POLISHED_DIORITE->getData()),
           Stone(StoneBlock::Variant::SMOOTH_DIORITE));
    addCut(recipes, new ItemInstance(Blocks::smooth_diorite_stairs, 1), Stone(StoneBlock::Variant::SMOOTH_DIORITE));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::POLISHED_DIORITE->getData()),
           Stone(StoneBlock::Variant::DIORITE));
    addCut(recipes, new ItemInstance(Blocks::smooth_diorite_stairs, 1), Stone(StoneBlock::Variant::DIORITE));
    addCut(recipes, Stone(StoneBlock::Variant::SMOOTH_GRANITE), Stone(StoneBlock::Variant::GRANITE));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::POLISHED_GRANITE->getData()),
           Stone(StoneBlock::Variant::SMOOTH_GRANITE));
    addCut(recipes, new ItemInstance(Blocks::smooth_granite_stairs, 1), Stone(StoneBlock::Variant::SMOOTH_GRANITE));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::POLISHED_GRANITE->getData()),
           Stone(StoneBlock::Variant::GRANITE));
    addCut(recipes, new ItemInstance(Blocks::smooth_granite_stairs, 1), Stone(StoneBlock::Variant::GRANITE));

    addCut(recipes, new ItemInstance(Blocks::prismarine_slab, 2, PrismarineBlock::Variant::BRICKS->getData()),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::BRICKS->getData()));
    addCut(recipes, new ItemInstance(Blocks::prismarine_bricks_stairs, 1, 0),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::BRICKS->getData()));
    addCut(recipes, new ItemInstance(Blocks::prismarine_slab, 2, PrismarineBlock::Variant::ROUGH->getData()),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::ROUGH->getData()));
    addCut(recipes, new ItemInstance(Blocks::prismarine_stairs, 1, 0),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::ROUGH->getData()));
    addCut(recipes, Wall(WallBlock::Variant::PRISMARINE),
           new ItemInstance(Blocks::prismarine, 1, PrismarineBlock::Variant::ROUGH->getData()));
    addCut(recipes, new ItemInstance(Blocks::purpur_pillar, 1, 0), Blocks::purpur_block);
    addCut(recipes, new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::DEFAULT->getData()),
           Blocks::purpur_block);
    addCut(recipes, new ItemInstance(Blocks::purpur_stairs, 1, 0), Blocks::purpur_block);

    addCut(recipes, new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::CHISELED->getData()),
           new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::LINES_Y->getData()),
           new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::QUARTZ->getData()),
           new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::quartz_stairs, 1),
           new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::DEFAULT->getData()));
    addCut(recipes,
           new ItemInstance(Blocks::prismarine_slab, 2, PrismarineSlabBlock::Variant::RED_NETHER_BRICK->getData()),
           new ItemInstance(Blocks::red_nether_brick, 1, 0));
    addCut(recipes, Wall(WallBlock::Variant::RED_NETHER_BRICK), Blocks::red_nether_brick);
    addCut(recipes, new ItemInstance(Blocks::red_nether_brick_stairs, 1), Blocks::red_nether_brick);

    addCut(recipes, new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::SMOOTH->getData()),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::CHISELED->getData()),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::RED_SANDSTONE->getData()),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::RED_SANDSTONE->getData()),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::CHISELED->getData()));
    addCut(recipes,
           new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::CUT_RED_SANDSTONE->getData()),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::SMOOTH->getData()));
    addCut(recipes, Wall(WallBlock::Variant::RED_SANDSTONE),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::red_sandstone_stairs, 1),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::DEFAULT->getData()));
    addCut(recipes, new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SMOOTH->getData()),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SANDSTONE->getData()));
    addCut(recipes, new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::CHISELED->getData()),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SANDSTONE->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::SAND->getData()),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SANDSTONE->getData()));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::SAND->getData()),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::CHISELED->getData()));
    addCut(recipes, new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::CUT_SANDSTONE->getData()),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SMOOTH->getData()));
    addCut(recipes, Wall(WallBlock::Variant::SANDSTONE),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SANDSTONE->getData()));
    addCut(recipes, new ItemInstance(Blocks::sandstone_stairs, 1),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SANDSTONE->getData()));

    addCut(recipes, new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::SMOOTH_QUARTZ->getData()),
           new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::SMOOTH114->getData()));
    addCut(recipes, new ItemInstance(Blocks::smooth_quartz_stairs, 1),
           new ItemInstance(Blocks::quartz_block, 1, QuartzBlock::Variant::SMOOTH114->getData()));
    addCut(recipes,
           new ItemInstance(Blocks::stone_slab2, 2, NewStoneSlabBlock::Variant::SMOOTH_RED_SANDSTONE->getData()),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::SMOOTH114->getData()));
    addCut(recipes, new ItemInstance(Blocks::smooth_red_sandstone_stairs, 1),
           new ItemInstance(Blocks::red_sandstone, 1, RedSandStoneBlock::Variant::SMOOTH114->getData()));
    addCut(recipes,
           new ItemInstance(Blocks::prismarine_slab, 2, PrismarineSlabBlock::Variant::SMOOTH_SANDSTONE->getData()),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SMOOTH114->getData()));
    addCut(recipes, new ItemInstance(Blocks::smooth_sandstone_stairs, 1),
           new ItemInstance(Blocks::sandstone, 1, SandStoneBlock::SMOOTH114->getData()));

    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::STONE->getData()),
           Blocks::smooth_stone);
    addCut(recipes, new ItemInstance(Blocks::purpur_slab, 2, PurpurSlabBlock::Variant::STONE->getData()),
           Stone(StoneBlock::Variant::STONE));
    addCut(recipes, new ItemInstance(Blocks::stone_stairs, 1), Stone(StoneBlock::Variant::STONE));
    addCut(recipes, new ItemInstance(Blocks::stonebrick, 1), Stone(StoneBlock::Variant::STONE));
    addCut(recipes, new ItemInstance(Blocks::stonebrick, 1, StoneBrickBlock::Variant::CHISELED->getData()),
           new ItemInstance(Blocks::stone, 1));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::SMOOTHBRICK->getData()),
           new ItemInstance(Blocks::stone, 1));
    addCut(recipes, Wall(WallBlock::Variant::STONE_BRICK), new ItemInstance(Blocks::stone, 1));
    addCut(recipes, new ItemInstance(Blocks::stone_brick_stairs, 1), new ItemInstance(Blocks::stone, 1));
    addCut(recipes, new ItemInstance(Blocks::stone_slab, 2, StoneSlabBlock::Variant::SMOOTHBRICK->getData()),
           new ItemInstance(Blocks::stonebrick, 1));
    addCut(recipes, Wall(WallBlock::Variant::STONE_BRICK), new ItemInstance(Blocks::stonebrick, 1));
    addCut(recipes, new ItemInstance(Blocks::stone_brick_stairs, 1), new ItemInstance(Blocks::stonebrick, 1));
}
#endif
