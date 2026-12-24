#ifndef GAME_ITEM_QUICKCHARGEENCHANTMENT_HPP
#define GAME_ITEM_QUICKCHARGEENCHANTMENT_HPP

#include "game/item/Enchantment.hpp"

class EquipmentSlot;

class QuickChargeEnchantment : public Enchantment
{
public:
    QuickChargeEnchantment(const Rarity* rarity, arrayWithLength<const EquipmentSlot*> slots);
    virtual int getMinCost(int level);
    virtual int getMaxCost(int level);
    virtual int getMaxLevel();
    virtual ~QuickChargeEnchantment();
};

#endif
