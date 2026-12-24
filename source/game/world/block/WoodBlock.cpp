#include "game/world/block/WoodBlock.hpp"

#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"

AbstractProperty<int>* WoodBlock::WOOD_TYPE =
    static_cast<AbstractProperty<int>*>(IntegerProperty::create(L"woodType", 0, 5));
AbstractProperty<bool>* WoodBlock::STRIPPED = static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"stripped"));

static const int WOOD_NAME_IDS[6] = {IDS_TILE_WOOD_OAK,    IDS_TILE_WOOD_SPRUCE, IDS_TILE_WOOD_BIRCH,
                                     IDS_TILE_WOOD_JUNGLE, IDS_TILE_WOOD_ACACIA, IDS_TILE_WOOD_DARK_OAK};
static const int STRIPPED_WOOD_NAME_IDS[6] = {
    IDS_TILE_WOOD_OAK_STRIPPED,    IDS_TILE_WOOD_SPRUCE_STRIPPED, IDS_TILE_WOOD_BIRCH_STRIPPED,
    IDS_TILE_WOOD_JUNGLE_STRIPPED, IDS_TILE_WOOD_ACACIA_STRIPPED, IDS_TILE_WOOD_DARK_OAK_STRIPPED};
static const int STRIPPED_WOOD_DESCRIPTION_IDS[6] = {
    IDS_DESC_STRIPPED_WOOD_OAK,    IDS_DESC_STRIPPED_WOOD_SPRUCE, IDS_DESC_STRIPPED_WOOD_BIRCH,
    IDS_DESC_STRIPPED_WOOD_JUNGLE, IDS_DESC_STRIPPED_WOOD_ACACIA, IDS_DESC_STRIPPED_LOG_DARK_OAK};

static const wchar_t* const ICON_NAMES[6][2] = {
    {L"log_oak", L"stripped_log_oak"},       {L"log_spruce", L"stripped_log_spruce"},
    {L"log_birch", L"stripped_log_birch"},   {L"log_jungle", L"stripped_log_jungle"},
    {L"log_acacia", L"stripped_log_acacia"}, {L"log_big_oak", L"stripped_log_dark_oak"},
};

WoodBlock::WoodBlock() : Block(Material::WOOD)
{
    for (int woodType = 0; woodType < 6; woodType++)
    {
        mIcons[woodType][0] = NULL;
        mIcons[woodType][1] = NULL;
    }
    Block::DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue(WOOD_TYPE, 0)->setValue<bool>(STRIPPED, false));
}

unsigned int WoodBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    unsigned int id = Item::getId(tooltipData.m_pItemInstance->getItem());
    if ((id == 0x102 || id == 0x10f || id == 0x113 || id == 0x117 || id == 0x11e)
        && tooltipData.m_eInteractionResult == InteractionResult::eInteractionResult_Success
        && !Minecraft::InMiniGame(eMiniGameId_Any, true))
        return IDS_TOOLTIPS_STRIP;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* WoodBlock::getBlockState(int data)
{
    int woodType = data & 7;
    if (woodType > 5)
        woodType = 0;
    return defaultBlockState()->setValue(WOOD_TYPE, woodType)->setValue<bool>(STRIPPED, ((data >> 3) & 1) != 0);
}

int WoodBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return (state->getValue(STRIPPED) ? 8 : 0) | state->getValue(WOOD_TYPE);
}

bool WoodBlock::isStrippable(const BlockState* state)
{
    return !state->getValue(STRIPPED);
}

const BlockState* WoodBlock::getStrippedBlock(const BlockState* state)
{
    return state->setValue<bool>(STRIPPED, true);
}

int WoodBlock::getSpawnResourcesAuxValue(const BlockState* state)
{
    return convertBlockStateToLegacyData(state);
}

int WoodBlock::getDescriptionId(int auxValue)
{
    const BlockState* state = auxValue == -1 ? defaultBlockState() : getBlockState(auxValue);
    int woodType = state->getValue(WOOD_TYPE);
    return state->getValue(STRIPPED) ? STRIPPED_WOOD_NAME_IDS[woodType] : WOOD_NAME_IDS[woodType];
}

int WoodBlock::getUseDescriptionId(int auxValue)
{
    const BlockState* state = auxValue == -1 ? defaultBlockState() : getBlockState(auxValue);
    if (!state->getValue(STRIPPED))
        return IDS_DESC_WOOD;
    return STRIPPED_WOOD_DESCRIPTION_IDS[state->getValue(WOOD_TYPE)];
}

void WoodBlock::registerIcons(IconRegister* iconRegister)
{
    for (int woodType = 0; woodType < 6; woodType++)
    {
        mIcons[woodType][0] = iconRegister->registerIcon(ICON_NAMES[woodType][0]);
        mIcons[woodType][1] = iconRegister->registerIcon(ICON_NAMES[woodType][1]);
    }
}

TextureAtlasSprite* WoodBlock::getTexture(const Direction* direction, const BlockState* state)
{
    return mIcons[state->getValue(WOOD_TYPE)][state->getValue(STRIPPED) ? 1 : 0];
}

BlockStateDefinition* WoodBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {WOOD_TYPE, STRIPPED};
    return new BlockStateDefinition(this, properties, 2);
}
