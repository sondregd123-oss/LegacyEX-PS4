#ifndef GAME_ITEM_ARROWPIERCINGENCHANTMENT_HPP
#define GAME_ITEM_ARROWPIERCINGENCHANTMENT_HPP

#include "game/item/Enchantment.hpp"

class EquipmentSlot;

class ArrowPiercingEnchantment : public Enchantment
{
public:
    ArrowPiercingEnchantment(const Rarity* rarity, arrayWithLength<const EquipmentSlot*> slots);
    virtual int getMinCost(int level);
    virtual int getMaxCost(int level);
    virtual int getMaxLevel();
    virtual bool checkCompatibility(const Enchantment* other) const;
    virtual ~ArrowPiercingEnchantment();
};

#endif
