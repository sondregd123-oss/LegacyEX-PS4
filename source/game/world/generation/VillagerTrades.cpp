#include "game/world/generation/VillagerTrades.hpp"

#include "game/core/DyeColor.hpp"
#include "game/core/MapDecoration.hpp"
#include "game/core/Mth.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/BannerItem.hpp"
#include "game/item/EnchantedBookItem.hpp"
#include "game/item/Enchantment.hpp"
#include "game/item/EnchantmentHelper.hpp"
#include "game/item/EnchantmentInstance.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/MapItem.hpp"
#include "game/item/MapItemSavedData.hpp"
#include "game/item/MerchantRecipe.hpp"
#include "game/item/MerchantRecipeList.hpp"
#include "game/item/PotionUtils.hpp"
#include "game/item/Potions.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/MappedRegistry.hpp"
#include "game/world/generation/LargeFeature.hpp"
#include "game/world/generation/PlayerUID.hpp"
#include "game/world/generation/Villager.hpp"

namespace
{

not_null_ptr<ItemInstance> item(Item* item, int count, int auxValue = 0)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(item, count, auxValue));
}

not_null_ptr<ItemInstance> block(Block* block, int count, int auxValue = 0)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(block, count, auxValue));
}

not_null_ptr<ItemInstance> emeralds(int count)
{
    return item(Items::emerald, count);
}

void add(MerchantRecipeList* list, int tier, not_null_ptr<ItemInstance> buyA, not_null_ptr<ItemInstance> buyB,
         not_null_ptr<ItemInstance> sell, int traderExp, float priceMultiplier, int maxUses)
{
    list->push_back(new MerchantRecipe(tier, buyA, buyB, sell, traderExp, priceMultiplier, 0.0f, maxUses));
}

void sell(MerchantRecipeList* list, int tier, not_null_ptr<ItemInstance> wanted, int emeraldCount, int traderExp,
          float priceMultiplier, int maxUses)
{
    add(list, tier, wanted, ItemInstance::EMPTY, emeralds(emeraldCount), traderExp, priceMultiplier, maxUses);
}

void buy(MerchantRecipeList* list, int tier, int emeraldCount, not_null_ptr<ItemInstance> given, int traderExp,
         float priceMultiplier, int maxUses)
{
    add(list, tier, emeralds(emeraldCount), ItemInstance::EMPTY, given, traderExp, priceMultiplier, maxUses);
}

not_null_ptr<ItemInstance> enchanted(Random* random, not_null_ptr<ItemInstance> item)
{
    int level = 5 + random->nextInt(15);
    return EnchantmentHelper::enchantItem(random, item, level, false);
}

not_null_ptr<ItemInstance> explorerMap(Villager* villager, const std::wstring& feature,
                                       const MapDecoration::Type* icon, int nameId)
{
    Level* level = villager->getLevel();
    BlockPos* target = level->findNearestMapFeature(feature, villager->getPosition(), false);
    if (target == NULL)
        return ItemInstance::EMPTY;

    not_null_ptr<ItemInstance> map = MapItem::setupNewMap(PlayerUID(0), level, 0, (double)target->x,
                                                          (double)target->z, 3, true, true);
    MapItem::renderBiomePreviewMap(level, map);
    MapItemSavedData::addTargetDecoration(map, *target, L"+", icon);
    map->setTranslatableName(nameId);
    return map;
}

void enchantedBook(MerchantRecipeList* list, int tier, Random* random, int traderExp)
{
    Enchantment* enchantment = Enchantment::enchantmentRegistry->getRandom(random);
    int level = Mth::nextInt(random, enchantment->getMinLevel(), enchantment->getMaxLevel());
    not_null_ptr<ItemInstance> book = EnchantedBookItem::createForEnchantment(
        new EnchantmentInstance(enchantment, level));
    int cost = random->nextInt(level * 10 + 5) + level * 3 + 2;
    if (cost > 64)
        cost = 64;
    add(list, tier, emeralds(cost), item(Items::book, 1), book, traderExp, 0.1f, 1);
}

void banner(MerchantRecipeList* list, int tier, Random* random, int traderExp, int maxUses)
{
    const DyeColor* color = DyeColor::byBlockData(random->nextInt(16));
    buy(list, tier, 3, not_null_ptr<ItemInstance>(BannerItem::makeBanner(color, NULL)), traderExp, 0.05f, maxUses);
}

void addArmorer(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::coal, 15), 1, 1, 0.05f, 4);
    static const int armorPrices[4] = {7, 4, 5, 9};
    Item* armor[4] = {Items::ironLeggings, Items::ironBoots, Items::ironHelmet, Items::ironChestplate};
    int choice = random->nextInt(4);
    buy(list, 0, armorPrices[choice], item(armor[choice], 1), 2, 0.05f, 1);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::ironIngot, 4), 1, 5, 0.05f, 4);
    choice = random->nextInt(3);
    if (choice == 0)
        buy(list, 1, 36, block(Blocks::bell, 1), 10, 0.0f, 1);
    else if (choice == 1)
        buy(list, 1, 1, item(Items::chainmailBoots, 1), 10, 0.1f, 1);
    else
        buy(list, 1, 3, item(Items::chainmailLeggings, 1), 10, 0.1f, 1);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::lavaBucket, 1), 1, 10, 0.0f, 4);
    static const int tier2Prices[3] = {1, 4, 5};
    Item* tier2[3] = {Items::chainmailHelmet, Items::chainmailChestplate, Items::shield};
    choice = random->nextInt(3);
    buy(list, 2, tier2Prices[choice], item(tier2[choice], 1), 20, 0.1f, 1);

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::diamond, 1), 1, 15, 0.05f, 4);
    if (random->nextInt(2) == 1)
    {
        not_null_ptr<ItemInstance> price = emeralds(8);
        add(list, 3, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondBoots, 1)), 30, 0.05f, 1);
    }
    else
    {
        not_null_ptr<ItemInstance> price = emeralds(14);
        add(list, 3, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondLeggings, 1)), 30, 0.05f, 1);
    }

    list->setTierXpRequirement(4, 310);
    if (random->nextInt(2) == 1)
    {
        not_null_ptr<ItemInstance> price = emeralds(16);
        add(list, 4, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondChestplate, 1)), 30, 0.1f, 1);
    }
    else
    {
        not_null_ptr<ItemInstance> price = emeralds(8);
        add(list, 4, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondHelmet, 1)), 30, 0.05f, 1);
    }
}

void addButcher(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    static const int meatCounts[3] = {14, 4, 7};
    Item* meat[3] = {Items::chicken, Items::rabbit, Items::porkchop};
    int choice = random->nextInt(3);
    sell(list, 0, item(meat[choice], meatCounts[choice]), 1, 1, 0.05f, 4);
    buy(list, 0, 1, item(Items::rabbitStew, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::coal, 15), 1, 5, 0.05f, 4);
    static const int cookedPrices[4] = {5, 1, 1, 1};
    static const int cookedCounts[4] = {5, 4, 3, 4};
    Item* cooked[4] = {Items::cookedRabbit, Items::cookedChicken, Items::cookedPorkchop, Items::cookedMutton};
    choice = random->nextInt(4);
    buy(list, 1, cookedPrices[choice], item(cooked[choice], cookedCounts[choice]), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    if (random->nextInt(2) == 1)
        sell(list, 2, item(Items::mutton, 8), 1, 10, 0.05f, 4);
    else
        sell(list, 2, item(Items::beef, 10), 1, 10, 0.05f, 4);
    buy(list, 2, 1, item(Items::cookedBeef, 3), 20, 0.5f, 4);

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::driedKelp, 18), 1, 15, 0.05f, 4);

    list->setTierXpRequirement(4, 310);
    sell(list, 4, item(Items::sweetBerries, 10), 1, 0, 0.05f, 4);
}

void addCartographer(Villager* villager, MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::paper, 24), 1, 1, 0.05f, 4);
    buy(list, 0, 1, item(Items::map, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, block(Blocks::glass_pane, 10), 1, 5, 0.05f, 4);
    buy(list, 1, 7, item(Items::itemFrame, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    not_null_ptr<ItemInstance> monument = explorerMap(villager, LargeFeature::MONUMENT,
                                                      &MapDecoration::Type::TYPES[15],
                                                      IDS_ITEM_FILLED_MAP_OCEAN_MONUMENT);
    not_null_ptr<ItemInstance> mansion = explorerMap(villager, LargeFeature::MANSION, &MapDecoration::Type::TYPES[14],
                                                     IDS_ITEM_FILLED_MAP_WOODLAND_MANSION);
    if (monument->isEmpty() && !mansion->isEmpty())
    {
        add(list, 2, emeralds(12), item(Items::compass, 1), mansion, 10, 0.1f, 4);
    }
    else if (!monument->isEmpty() && mansion->isEmpty())
    {
        add(list, 2, emeralds(16), item(Items::compass, 1), monument, 10, 0.1f, 4);
    }
    else if (!monument->isEmpty() && !mansion->isEmpty())
    {
        bool pickMonument = random->nextBoolean();
        add(list, 2, emeralds(pickMonument ? 12 : 16), item(Items::compass, 1), pickMonument ? monument : mansion, 10,
            0.1f, 4);
    }

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::compass, 1), 1, 15, 0.05f, 4);
    banner(list, 3, random, 30, 4);

    list->setTierXpRequirement(4, 310);
    int choice = random->nextInt(3);
    if (choice == 0)
        buy(list, 4, 1, item(Items::bannerPattern, 1, 2), 0, 0.05f, 1);
    else if (choice == 1)
        buy(list, 4, 2, item(Items::bannerPattern, 1, 4), 0, 0.05f, 1);
    else
        buy(list, 4, 2, item(Items::bannerPattern, 1, 5), 0, 0.05f, 1);
}

void addCleric(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::rottenFlesh, 32), 1, 1, 0.05f, 4);
    buy(list, 0, 1, item(Items::redstone, 4), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::goldIngot, 3), 1, 5, 0.05f, 4);
    buy(list, 1, 1, item(Items::dye, 1, 15 - DyeColor::BLUE->getBlockData()), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::rabbitFoot, 4), 1, 10, 0.05f, 4);
    buy(list, 2, 4, item(Items::glowstoneDust, 1), 20, 0.05f, 4);

    list->setTierXpRequirement(3, 160);
    if (random->nextInt(2) == 1)
        sell(list, 3, item(Items::glassBottle, 9), 1, 20, 0.05f, 4);
    else
        sell(list, 3, item(Items::turtleShellPiece, 4), 1, 15, 0.05f, 4);
    buy(list, 3, 5, item(Items::enderPearl, 1), 30, 0.05f, 4);

    list->setTierXpRequirement(4, 310);
    sell(list, 4, item(Items::netherWart, 22), 1, 0, 0.05f, 4);
    buy(list, 4, 3, item(Items::experienceBottle, 1), 0, 0.05f, 4);
}

void addFarmer(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    static const int cropCounts[4] = {20, 26, 15, 22};
    Item* crops[4] = {Items::wheat, Items::potato, Items::beetroot, Items::carrot};
    int choice = random->nextInt(4);
    sell(list, 0, item(crops[choice], cropCounts[choice]), 1, 1, 0.05f, 4);
    buy(list, 0, 1, item(Items::bread, 6), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, block(Blocks::pumpkin, 6), 1, 5, 0.05f, 4);
    if (random->nextInt(2) == 1)
        buy(list, 1, 1, item(Items::apple, 4), 10, 0.05f, 4);
    else
        buy(list, 1, 1, item(Items::pumpkinPie, 4), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::melon, 4), 1, 10, 0.05f, 4);
    buy(list, 2, 3, item(Items::cookie, 18), 20, 0.05f, 4);

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::egg, 16), 1, 15, 0.0f, 2);
    buy(list, 3, 1, item(Items::cake, 1), 30, 0.05f, 4);

    list->setTierXpRequirement(4, 310);
    if (random->nextInt(2) == 1)
        buy(list, 4, 4, item(Items::speckledMelon, 3), 30, 0.05f, 4);
    else
        buy(list, 4, 3, item(Items::goldenCarrot, 3), 30, 0.05f, 4);
}

void addFisherman(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    if (random->nextInt(2) == 1)
        sell(list, 0, item(Items::coal, 10), 1, 1, 0.05f, 4);
    else
        sell(list, 0, item(Items::string, 20), 1, 1, 0.05f, 4);
    if (random->nextInt(2) == 1)
        add(list, 0, emeralds(1), item(Items::fish, 6), item(Items::cookedFish, 6), 2, 0.05f, 4);
    else
        buy(list, 0, 3, item(Items::fishBucket, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::fish, 15), 1, 5, 0.05f, 4);
    if (random->nextInt(2) == 1)
        add(list, 1, emeralds(1), item(Items::fish, 6, 1), item(Items::cookedFish, 6, 1), 10, 0.05f, 4);
    else
        buy(list, 1, 2, block(Blocks::campfire, 1), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::fish, 13, 1), 1, 10, 0.05f, 4);
    {
        not_null_ptr<ItemInstance> price = emeralds(6);
        add(list, 2, price, ItemInstance::EMPTY, enchanted(random, item(Items::fishingRod, 1)), 20, 0.1f, 1);
    }

    list->setTierXpRequirement(3, 160);
    if (random->nextInt(2) == 1)
    {
        Item* boats[5] = {Items::birchBoat, Items::darkOakBoat, Items::jungleBoat, Items::boat, Items::spruceBoat};
        int boat = random->nextInt(6);
        sell(list, 3, item(boat == 0 ? Items::acaciaBoat : boats[boat - 1], 1), 1, 10, 0.0f, 4);
    }
    else
    {
        sell(list, 3, item(Items::fish, 1, 2), 1, 15, 0.0f, 4);
    }

    list->setTierXpRequirement(4, 310);
    sell(list, 4, item(Items::fish, 1, 3), 1, 0, 0.0f, 4);
}

void addFletcher(Villager* villager, MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::stick, 32), 1, 1, 0.05f, 4);
    if (random->nextInt(2) == 1)
        add(list, 0, emeralds(1), block(Blocks::gravel, 10), item(Items::flint, 10), 2, 0.05f, 4);
    else
        buy(list, 0, 1, item(Items::arrow, 5), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::flint, 26), 1, 5, 0.05f, 4);
    buy(list, 1, 1, item(Items::bow, 1), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::string, 14), 1, 20, 0.05f, 4);
    not_null_ptr<ItemInstance> mansion = explorerMap(villager, LargeFeature::MANSION, &MapDecoration::Type::TYPES[14],
                                                     IDS_ITEM_FILLED_MAP_WOODLAND_MANSION);
    if (!mansion->isEmpty() && random->nextInt(2) == 1)
        add(list, 2, emeralds(12), item(Items::compass, 1), mansion, 10, 0.1f, 1);
    else
        buy(list, 2, 3, item(Items::crossbow, 1), 20, 0.05f, 4);

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::feather, 24), 1, 15, 0.05f, 4);
    {
        not_null_ptr<ItemInstance> price = emeralds(8);
        add(list, 3, price, ItemInstance::EMPTY, enchanted(random, item(Items::bow, 1)), 30, 0.05f, 4);
    }

    list->setTierXpRequirement(4, 310);
    sell(list, 4, block(Blocks::tripwire_hook, 8), 1, 0, 0.05f, 4);
    if (random->nextInt(2) == 1)
    {
        Potion* potions[15] = {Potions::NIGHT_VISION, Potions::INVISIBILITY,    Potions::LEAPING,
                               Potions::FIRE_RESISTANCE, Potions::SWIFTNESS,     Potions::SLOWNESS,
                               Potions::WATER_BREATHING, Potions::HEALING,       Potions::HARMING,
                               Potions::POISON,       Potions::REGENERATION,     Potions::STRENGTH,
                               Potions::WEAKNESS,     Potions::WITHER,           Potions::TURTLE_MASTER};
        not_null_ptr<ItemInstance> price = emeralds(2);
        not_null_ptr<ItemInstance> arrows = item(Items::arrow, 5);
        not_null_ptr<ItemInstance> tipped = item(Items::tippedArrow, 5);
        PotionUtils::setPotion(tipped, potions[random->nextInt(15)]);
        add(list, 4, price, arrows, tipped, 0, 0.05f, 4);
    }
    else
    {
        not_null_ptr<ItemInstance> price = emeralds(8);
        add(list, 4, price, ItemInstance::EMPTY, enchanted(random, item(Items::crossbow, 1)), 0, 0.05f, 4);
    }
}

void addLeatherworker(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::leather, 6), 1, 1, 0.05f, 4);
    if (random->nextInt(2) == 1)
        buy(list, 0, 7, item(Items::leatherChestplate, 1), 2, 0.1f, 1);
    else
        buy(list, 0, 3, item(Items::leatherLeggings, 1), 2, 0.1f, 1);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::flint, 26), 1, 5, 0.05f, 4);
    if (random->nextInt(2) == 1)
        buy(list, 1, 4, item(Items::leatherBoots, 1), 10, 0.1f, 1);
    else
        buy(list, 1, 5, item(Items::leatherHelmet, 1), 10, 0.1f, 1);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::rabbitHide, 9), 1, 10, 0.05f, 4);
    {
        not_null_ptr<ItemInstance> price = emeralds(7);
        add(list, 2, price, ItemInstance::EMPTY, enchanted(random, item(Items::leatherChestplate, 1)), 20, 0.05f, 1);
    }

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::turtleShellPiece, 4), 1, 15, 0.05f, 4);
    buy(list, 3, 6, item(Items::leatherHorseArmor, 1), 30, 0.1f, 1);

    list->setTierXpRequirement(4, 310);
    {
        not_null_ptr<ItemInstance> price = emeralds(5);
        add(list, 4, price, ItemInstance::EMPTY, enchanted(random, item(Items::leatherHelmet, 1)), 0, 0.1f, 4);
    }
    buy(list, 4, 10, item(Items::saddle, 1), 0, 0.1f, 1);
}

void addLibrarian(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::paper, 24), 1, 1, 0.05f, 4);
    if (random->nextInt(2) == 1)
        enchantedBook(list, 0, random, 2);
    else
        buy(list, 0, 6, block(Blocks::bookshelf, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::book, 4), 1, 5, 0.05f, 4);
    if (random->nextInt(2) == 1)
        enchantedBook(list, 1, random, 10);
    else
        buy(list, 1, 1, block(Blocks::lantern, 1), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::dye, 5), 1, 10, 0.05f, 4);
    if (random->nextInt(2) == 1)
        enchantedBook(list, 2, random, 20);
    else
        buy(list, 2, 1, block(Blocks::glass, 4), 20, 0.05f, 4);

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::writableBook, 1), 1, 15, 0.0f, 1);
    int choice = random->nextInt(3);
    if (choice == 2)
        enchantedBook(list, 3, random, 30);
    else if (choice == 1)
        buy(list, 3, 5, item(Items::clock, 1), 30, 0.05f, 1);
    else
        buy(list, 3, 4, item(Items::compass, 1), 30, 0.05f, 4);

    list->setTierXpRequirement(4, 310);
    buy(list, 4, 20, item(Items::nameTag, 1), 0, 0.1f, 4);
}

void addShepherd(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    static const int wool[4] = {0, 7, 12, 15};
    sell(list, 0, block(Blocks::wool, 18, wool[random->nextInt(4)]), 1, 1, 0.05f, 4);
    buy(list, 0, 2, item(Items::shears, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    static const int apprenticeDyes[5] = {12, 14, 5, 16, 17};
    sell(list, 1, item(Items::dye, 12, apprenticeDyes[random->nextInt(5)]), 1, 5, 0.05f, 4);
    if (random->nextInt(2) == 1)
        buy(list, 1, 1, block(Blocks::carpet, 1, random->nextInt(16)), 10, 0.05f, 4);
    else
        buy(list, 1, 1, block(Blocks::wool, 1, random->nextInt(16)), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    static const int journeymanDyes[5] = {10, 6, 8, 19, 2};
    sell(list, 2, item(Items::dye, 12, journeymanDyes[random->nextInt(5)]), 1, 10, 0.05f, 4);
    buy(list, 2, 3, item(Items::bed, 1, random->nextInt(16)), 20, 0.05f, 1);

    list->setTierXpRequirement(3, 160);
    static const int expertDyes[6] = {1, 1, 7, 13, 18, 9};
    sell(list, 3, item(Items::dye, 12, expertDyes[random->nextInt(6)]), 1, 15, 0.05f, 4);
    banner(list, 3, random, 30, 1);

    list->setTierXpRequirement(4, 310);
    buy(list, 4, 2, item(Items::painting, 3), 0, 0.05f, 4);
}

void addMason(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::clayBall, 10), 1, 1, 0.05f, 4);
    buy(list, 0, 2, item(Items::brick, 16), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, block(Blocks::stone, 20), 1, 5, 0.05f, 4);
    buy(list, 1, 1, block(Blocks::stonebrick, 4, 3), 10, 0.05f, 4);

    list->setTierXpRequirement(2, 60);
    static const int stone[3] = {1, 5, 3};
    static const int polished[3] = {2, 6, 4};
    sell(list, 2, block(Blocks::stone, 16, stone[random->nextInt(3)]), 1, 10, 0.05f, 4);
    buy(list, 2, 1, block(Blocks::stone, 16, polished[random->nextInt(3)]), 10, 0.05f, 4);

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::quartz, 12), 1, 15, 0.05f, 4);
    Block* terracotta[16] = {Blocks::black_glazed_terracotta,  Blocks::blue_glazed_terracotta,
                             Blocks::brown_glazed_terracotta,  Blocks::cyan_glazed_terracotta,
                             Blocks::gray_glazed_terracotta,   Blocks::green_glazed_terracotta,
                             Blocks::light_blue_glazed_terracotta, Blocks::lime_glazed_terracotta,
                             Blocks::magenta_glazed_terracotta, Blocks::orange_glazed_terracotta,
                             Blocks::pink_glazed_terracotta,   Blocks::purple_glazed_terracotta,
                             Blocks::red_glazed_terracotta,    Blocks::silver_glazed_terracotta,
                             Blocks::white_glazed_terracotta,  Blocks::yellow_glazed_terracotta};
    buy(list, 3, 1, block(terracotta[random->nextInt(16)], 12), 30, 0.05f, 4);

    list->setTierXpRequirement(4, 310);
    buy(list, 4, 1, block(Blocks::quartz_block, 1, 1), 0, 0.1f, 4);
}

void addToolsmith(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::coal, 15), 1, 1, 0.05f, 4);
    Item* tools[4] = {Items::stoneAxe, Items::stoneShovel, Items::stonePickaxe, Items::stoneHoe};
    buy(list, 0, 1, item(tools[random->nextInt(4)], 1), 2, 0.1f, 2);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::ironIngot, 4), 1, 5, 0.05f, 4);
    buy(list, 1, 36, block(Blocks::bell, 1), 10, 0.05f, 1);

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::flint, 30), 1, 10, 0.05f, 4);
    static const int toolPrices[4] = {1, 2, 3, 9};
    static const float toolMultipliers[4] = {0.05f, 0.1f, 0.1f, 0.1f};
    Item* ironTools[4] = {Items::ironAxe, Items::ironShovel, Items::ironPickaxe, Items::diamondHoe};
    int choice = random->nextInt(4);
    {
        not_null_ptr<ItemInstance> price = emeralds(toolPrices[choice]);
        add(list, 2, price, ItemInstance::EMPTY, enchanted(random, item(ironTools[choice], 1)), 20,
            toolMultipliers[choice], 1);
    }

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::diamond, 1), 1, 15, 0.05f, 4);
    if (random->nextInt(2) == 1)
    {
        not_null_ptr<ItemInstance> price = emeralds(5);
        add(list, 3, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondShovel, 1)), 30, 0.1f, 1);
    }
    else
    {
        not_null_ptr<ItemInstance> price = emeralds(12);
        add(list, 3, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondAxe, 1)), 30, 0.1f, 1);
    }

    list->setTierXpRequirement(4, 310);
    {
        not_null_ptr<ItemInstance> price = emeralds(13);
        add(list, 4, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondPickaxe, 1)), 0, 0.0f, 1);
    }
}

void addWeaponsmith(MerchantRecipeList* list, Random* random)
{
    list->setTierXpRequirement(0, 0);
    sell(list, 0, item(Items::coal, 15), 1, 1, 0.05f, 4);
    buy(list, 0, 3, item(Items::ironPickaxe, 1), 2, 0.05f, 4);

    list->setTierXpRequirement(1, 10);
    sell(list, 1, item(Items::ironIngot, 4), 1, 5, 0.05f, 4);
    {
        not_null_ptr<ItemInstance> price = emeralds(2);
        add(list, 1, price, ItemInstance::EMPTY, enchanted(random, item(Items::ironSword, 1)), 10, 0.05f, 1);
    }

    list->setTierXpRequirement(2, 60);
    sell(list, 2, item(Items::flint, 24), 1, 10, 0.05f, 4);
    {
        not_null_ptr<ItemInstance> price = emeralds(36);
        add(list, 2, price, ItemInstance::EMPTY, enchanted(random, block(Blocks::bell, 1)), 20, 0.0f, 1);
    }

    list->setTierXpRequirement(3, 160);
    sell(list, 3, item(Items::diamond, 1), 1, 15, 0.05f, 4);
    {
        not_null_ptr<ItemInstance> price = emeralds(8);
        add(list, 3, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondSword, 1)), 30, 0.05f, 1);
    }

    list->setTierXpRequirement(4, 310);
    {
        not_null_ptr<ItemInstance> price = emeralds(12);
        add(list, 4, price, ItemInstance::EMPTY, enchanted(random, item(Items::diamondAxe, 1)), 0, 0.05f, 1);
    }
}

}

void VillagerTrades::addOffers(Villager* villager, int profession, MerchantRecipeList* list, Random* random)
{
    switch (profession)
    {
    case Villager::PROFESSION_ARMORER:
        addArmorer(list, random);
        break;
    case Villager::PROFESSION_BUTCHER:
        addButcher(list, random);
        break;
    case Villager::PROFESSION_CARTOGRAPHER:
        addCartographer(villager, list, random);
        break;
    case Villager::PROFESSION_CLERIC:
        addCleric(list, random);
        break;
    case Villager::PROFESSION_FARMER:
        addFarmer(list, random);
        break;
    case Villager::PROFESSION_FISHERMAN:
        addFisherman(list, random);
        break;
    case Villager::PROFESSION_FLETCHER:
        addFletcher(villager, list, random);
        break;
    case Villager::PROFESSION_LEATHERWORKER:
        addLeatherworker(list, random);
        break;
    case Villager::PROFESSION_LIBRARIAN:
        addLibrarian(list, random);
        break;
    case Villager::PROFESSION_SHEPHERD:
        addShepherd(list, random);
        break;
    case Villager::PROFESSION_MASON:
        addMason(list, random);
        break;
    case Villager::PROFESSION_TOOLSMITH:
        addToolsmith(list, random);
        break;
    case Villager::PROFESSION_WEAPONSMITH:
        addWeaponsmith(list, random);
        break;
    default:
        break;
    }
}
