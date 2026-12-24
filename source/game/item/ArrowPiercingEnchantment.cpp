#include "game/item/ArrowPiercingEnchantment.hpp"
#include "game/core/StringIds.hpp"

#include "game/item/EnchantmentCategory.hpp"
#include "game/item/Enchantments.hpp"

ArrowPiercingEnchantment::ArrowPiercingEnchantment(const Rarity* rarity, arrayWithLength<const EquipmentSlot*> slots)
    : Enchantment(rarity, EnchantmentCategory::CROSSBOW, slots)
{
    setDescriptionId((int)IDS_ENCHANTMENT_PIERCING);
}

int ArrowPiercingEnchantment::getMinCost(int level)
{
    return level * 10 - 9;
}

int ArrowPiercingEnchantment::getMaxCost(int level)
{
    return 50;
}

int ArrowPiercingEnchantment::getMaxLevel()
{
    return 4;
}

bool ArrowPiercingEnchantment::checkCompatibility(const Enchantment* other) const
{
    return Enchantment::checkCompatibility(other) && other != Enchantments::MULTISHOT;
}

ArrowPiercingEnchantment::~ArrowPiercingEnchantment()
{
}
