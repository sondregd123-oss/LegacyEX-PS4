#ifndef GAME_CORE_CROSSBOWCATEGORY_HPP
#define GAME_CORE_CROSSBOWCATEGORY_HPP

#include "game/item/CrossbowItem.hpp"
#include "game/item/EnchantmentCategory.hpp"

class CrossbowCategory : public EnchantmentCategory
{
public:
    virtual bool canEnchant(Item* item) const { return dynamic_cast<CrossbowItem*>(item) != NULL; }
};

#endif
