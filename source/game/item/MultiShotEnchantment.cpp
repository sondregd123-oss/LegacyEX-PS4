#include "game/item/MultiShotEnchantment.hpp"
#include "game/core/StringIds.hpp"

#include "game/item/EnchantmentCategory.hpp"
#include "game/item/Enchantments.hpp"

MultiShotEnchantment::MultiShotEnchantment(const Rarity* rarity, arrayWithLength<const EquipmentSlot*> slots)
    : Enchantment(rarity, EnchantmentCategory::CROSSBOW, slots)
{
    setDescriptionId((int)IDS_ENCHANTMENT_MULTISHOT);
}

int MultiShotEnchantment::getMinCost(int level)
{
    return 20;
}

int MultiShotEnchantment::getMaxCost(int level)
{
    return 50;
}

int MultiShotEnchantment::getMaxLevel()
{
    return 1;
}

bool MultiShotEnchantment::checkCompatibility(const Enchantment* other) const
{
    return Enchantment::checkCompatibility(other) && other != Enchantments::PIERCING;
}

MultiShotEnchantment::~MultiShotEnchantment()
{
}
