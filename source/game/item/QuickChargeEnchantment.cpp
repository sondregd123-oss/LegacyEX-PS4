#include "game/item/QuickChargeEnchantment.hpp"
#include "game/core/StringIds.hpp"

#include "game/item/EnchantmentCategory.hpp"

QuickChargeEnchantment::QuickChargeEnchantment(const Rarity* rarity, arrayWithLength<const EquipmentSlot*> slots)
    : Enchantment(rarity, EnchantmentCategory::CROSSBOW, slots)
{
    setDescriptionId((int)IDS_ENCHANTMENT_QUICK_CHARGE);
}

int QuickChargeEnchantment::getMinCost(int level)
{
    return level * 20 - 8;
}

int QuickChargeEnchantment::getMaxCost(int level)
{
    return 50;
}

int QuickChargeEnchantment::getMaxLevel()
{
    return 3;
}

QuickChargeEnchantment::~QuickChargeEnchantment()
{
}
