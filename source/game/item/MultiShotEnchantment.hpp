#ifndef GAME_ITEM_MULTISHOTENCHANTMENT_HPP
#define GAME_ITEM_MULTISHOTENCHANTMENT_HPP

#include "game/item/Enchantment.hpp"

class EquipmentSlot;

class MultiShotEnchantment : public Enchantment
{
public:
    MultiShotEnchantment(const Rarity* rarity, arrayWithLength<const EquipmentSlot*> slots);
    virtual int getMinCost(int level);
    virtual int getMaxCost(int level);
    virtual int getMaxLevel();
    virtual bool checkCompatibility(const Enchantment* other) const;
    virtual ~MultiShotEnchantment();
};

#endif
