#include "game/item/BannerPatternItem.hpp"

#include "game/core/ColourTable.hpp"
#include "game/core/HtmlString.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/L10N.hpp"
#include "game/core/StringFormat.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/ItemInstance.hpp"

static int PATTERN_NAMES[6] = {IDS_ITEM_BANNER_PATTERN_CREEPER, IDS_ITEM_BANNER_PATTERN_SKULL,
                               IDS_ITEM_BANNER_PATTERN_FLOWER,  IDS_ITEM_BANNER_PATTERN_THING,
                               IDS_ITEM_BANNER_PATTERN_BRICKS,  IDS_ITEM_BANNER_PATTERN_VINES};

BannerPatternItem::BannerPatternItem()
{
    setMaxDamage(0);
    setMaxStackSize(1);
}

void BannerPatternItem::appendHoverText(not_null_ptr<ItemInstance> itemInstance, boost::shared_ptr<Player> player,
                                        std::vector<HtmlString>* lines, bool advanced)
{
    Item::appendHoverText(itemInstance, player, lines, advanced);
    const wchar_t* name = L10N::GetString(PATTERN_NAMES[itemInstance->getAuxValue()]);
    lines->push_back(HtmlString(formatwstr(L"%ls", name), eMinecraftColour_HTMLColor_7, false, false, 0));
}

void BannerPatternItem::registerIcons(IconRegister* iconRegister)
{
    Item::registerIcons(iconRegister);
    mIcon = iconRegister->registerIcon(L"banner_pattern");
}

bool BannerPatternItem::isBannerPatternItem()
{
    return true;
}
