#include "game/world/block/CartographyTableBlock.hpp"

#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/StringIds.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/ui/CartographyMenu.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

DirectionProperty* CartographyTableBlock::FACING = NULL;

CartographyTableBlock::CartographyTableBlock() : Block(Material::WOOD)
{
    FACING = HorizontalDirectionalBlock::FACING;
    DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue(FACING, Direction::NORTH));
    mTopIcon = NULL;
    mSide1Icon = NULL;
    mSide2Icon = NULL;
    mSide3Icon = NULL;
}

unsigned int CartographyTableBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((tooltipData.m_bUseBlock || tooltipData.m_bUseItemOnBlock) && tooltipData.m_bCanPlace)
        return IDS_TOOLTIPS_USE;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* CartographyTableBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(FACING, Direction::from2DDataValue(data));
}

int CartographyTableBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(FACING)->get2DDataValue();
}

bool CartographyTableBlock::TestUse()
{
    return true;
}

bool CartographyTableBlock::use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                                InteractionHand::EInteractionHand, const Direction*, float, float, float,
                                bool clientSide)
{
    if (clientSide)
        return false;
    if (level->mIsClientSide)
        return true;
    CartographyTable table(level, pos);
    player->startBlockInteraction(table);
    return true;
}

void CartographyTableBlock::registerIcons(IconRegister* iconRegister)
{
    mTopIcon = iconRegister->registerIcon(L"cartography_table_top");
    mSide1Icon = iconRegister->registerIcon(L"cartography_table_side1");
    mSide2Icon = iconRegister->registerIcon(L"cartography_table_side2");
    mSide3Icon = iconRegister->registerIcon(L"cartography_table_side3");
}

TextureAtlasSprite* CartographyTableBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mTopIcon;
    if (direction == Direction::DOWN)
        return Blocks::planks->getTexture(direction, Blocks::planks->getBlockState(5));
    if (direction == Direction::SOUTH)
        return mSide1Icon;
    if (direction == Direction::WEST)
        return mSide2Icon;
    return mSide3Icon;
}

BlockStateDefinition* CartographyTableBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING};
    return new BlockStateDefinition(this, properties, 1);
}

CartographyTableBlock::CartographyTable::CartographyTable(Level* level, const BlockPos& pos) : InteractionObject()
{
    mLevel = level;
    mBlockPos = pos;
}

AbstractContainerMenu* CartographyTableBlock::CartographyTable::createMenu(boost::shared_ptr<Inventory> inventory,
                                                                          boost::shared_ptr<Player> player)
{
    return new CartographyMenu(inventory, mLevel, mBlockPos, player);
}

int CartographyTableBlock::CartographyTable::getTypeId(bool)
{
    return ClientboundContainerOpenPacket::CARTOGRAPHY_TABLE;
}

std::wstring CartographyTableBlock::CartographyTable::getName()
{
    return L"cartographyTable";
}

std::wstring CartographyTableBlock::CartographyTable::getCustomName()
{
    return L"";
}

bool CartographyTableBlock::CartographyTable::hasCustomName()
{
    return false;
}

std::wstring CartographyTableBlock::CartographyTable::getDisplayName()
{
    return L"";
}
