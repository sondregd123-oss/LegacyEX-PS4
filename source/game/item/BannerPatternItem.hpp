#ifndef GAME_ITEM_BANNERPATTERNITEM_HPP
#define GAME_ITEM_BANNERPATTERNITEM_HPP

#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/item/Item.hpp"

class HtmlString;
class IconRegister;
class Player;

class BannerPatternItem : public Item
{
public:
    BannerPatternItem();

    virtual void appendHoverText(not_null_ptr<ItemInstance> itemInstance, boost::shared_ptr<Player> player,
                                 std::vector<HtmlString>* lines, bool advanced);
    virtual void registerIcons(IconRegister* iconRegister);
    virtual bool isBannerPatternItem();
};

#endif
