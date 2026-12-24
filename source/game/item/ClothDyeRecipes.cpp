#include "game/item/ClothDyeRecipes.hpp"

#include "game/core/DyeColor.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/Recipes.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DoublePlantBlock.hpp"
#include "game/world/block/FlowerBlock.hpp"
#include "platform/pc/PcUpdate114.hpp"

#ifdef MINECRAFT_PC
static const int gDyeBlockColor114[20] = {15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 15, 11, 12, 0};

static ItemInstance* Dye(int auxValue)
{
    return new ItemInstance(Items::dye, 1, auxValue);
}

static void AddMix(Recipes* recipes, int count, int result, int a, int b)
{
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, count, result), L"zzg", Dye(a), Dye(b), L'D');
}

static void AddMix(Recipes* recipes, int count, int result, int a, int b, int c)
{
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, count, result), L"zzzg", Dye(a), Dye(b), Dye(c), L'D');
}

static void AddMix(Recipes* recipes, int count, int result, int a, int b, int c, int d)
{
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, count, result), L"zzzzg", Dye(a), Dye(b), Dye(c), Dye(d),
                                L"D");
}

static void AddFlower(Recipes* recipes, int count, int result, Block* block, int data)
{
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, count, result), L"zg", new ItemInstance(block, 1, data),
                                L'D');
}

static void AddRecipes114(Recipes* recipes)
{
    for (int dye = 0; dye < 20; ++dye)
    {
        int color = gDyeBlockColor114[dye];
        recipes->addShapelessRecipe(new ItemInstance(Blocks::wool, 1, color), L"zzg", Dye(dye),
                                    new ItemInstance(Blocks::wool, 1, -1), L'X');
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_hardened_clay, 8, color), L"sssczczg", L"###",
                                 L"#X#", L"###", L'#', new ItemInstance(Blocks::hardened_clay), L'X', Dye(dye), L'D');
        recipes->addShapelessRecipe(new ItemInstance(Blocks::concrete_powder, 8, color), L"zzzzzzzzzg", Dye(dye),
                                    new ItemInstance(Blocks::gravel), new ItemInstance(Blocks::gravel),
                                    new ItemInstance(Blocks::gravel), new ItemInstance(Blocks::gravel),
                                    new ItemInstance(Blocks::sand), new ItemInstance(Blocks::sand),
                                    new ItemInstance(Blocks::sand), new ItemInstance(Blocks::sand), L'D');
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_glass, 8, color), L"sssczczg", L"###", L"#X#",
                                 L"###", L'#', new ItemInstance(Blocks::glass), L'X', Dye(dye), L'D');
    }
    for (int color = 15; color >= 0; --color)
    {
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_glass_pane, 16, color), L"ssczg", L"###", L"###",
                                 L'#', new ItemInstance(Blocks::stained_glass, 1, color), L'D');
    }
    for (int dye = 0; dye < 20; ++dye)
    {
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_glass_pane, 8, gDyeBlockColor114[dye]), L"sssctczg",
                                 L"###", L"#X#", L"###", L'#', Blocks::glass_pane, L'X', Dye(dye), L'D');
    }

    AddFlower(recipes, 1, 11, Blocks::yellow_flower, FlowerBlock::Flower::DANDELION->getData());
    AddFlower(recipes, 1, 1, Blocks::red_flower, FlowerBlock::Flower::POPPY->getData());
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 3, 15), L"ig", Items::bone, L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 9, 15), L"tg", Blocks::bone_block, L'D');

    AddMix(recipes, 2, 9, 1, 19);
    AddMix(recipes, 2, 9, 1, 15);
    AddMix(recipes, 2, 14, 1, 11);
    AddMix(recipes, 2, 10, 2, 19);
    AddMix(recipes, 2, 10, 2, 15);
    AddMix(recipes, 2, 8, 16, 19);
    AddMix(recipes, 2, 8, 16, 15);
    AddMix(recipes, 2, 8, 0, 15);
    AddMix(recipes, 2, 8, 0, 19);
    AddMix(recipes, 3, 7, 16, 19, 19);
    AddMix(recipes, 2, 7, 8, 19);
    AddMix(recipes, 3, 7, 16, 15, 15);
    AddMix(recipes, 2, 7, 8, 15);
    AddMix(recipes, 3, 7, 0, 15, 15);
    AddMix(recipes, 3, 7, 0, 19, 19);
    AddMix(recipes, 2, 12, 17, 19);
    AddMix(recipes, 2, 12, 17, 15);
    AddMix(recipes, 2, 12, 4, 15);
    AddMix(recipes, 2, 12, 4, 19);
    AddMix(recipes, 2, 6, 17, 2);
    AddMix(recipes, 2, 6, 4, 2);
    AddMix(recipes, 2, 5, 17, 1);
    AddMix(recipes, 2, 5, 4, 1);
    AddMix(recipes, 2, 13, 5, 9);
    AddMix(recipes, 3, 13, 4, 1, 9);
    AddMix(recipes, 3, 13, 17, 1, 9);
    AddMix(recipes, 4, 13, 17, 1, 1, 15);
    AddMix(recipes, 4, 13, 17, 1, 1, 19);
    AddMix(recipes, 4, 13, 4, 1, 1, 15);
    AddMix(recipes, 4, 13, 4, 1, 1, 19);

    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, 16), L"zg", Dye(0), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, 17), L"zg", Dye(4), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, 18), L"zg", Dye(3), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, 19), L"zg", Dye(15), L'D');

    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, 12), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::BLUE_ORCHID->getData()),
                                L"D");
    AddFlower(recipes, 1, 13, Blocks::red_flower, FlowerBlock::Flower::ALLIUM->getData());
    AddFlower(recipes, 1, 7, Blocks::red_flower, FlowerBlock::Flower::HOUSTONIA->getData());
    AddFlower(recipes, 1, 1, Blocks::red_flower, FlowerBlock::Flower::RED_TULIP->getData());
    AddFlower(recipes, 1, 14, Blocks::red_flower, FlowerBlock::Flower::ORANGE_TULIP->getData());
    AddFlower(recipes, 1, 7, Blocks::red_flower, FlowerBlock::Flower::WHITE_TULIP->getData());
    AddFlower(recipes, 1, 9, Blocks::red_flower, FlowerBlock::Flower::PINK_TULIP->getData());
    AddFlower(recipes, 1, 7, Blocks::red_flower, FlowerBlock::Flower::OXEYE_DAISY->getData());
    AddFlower(recipes, 1, 17, Blocks::red_flower, FlowerBlock::Flower::CORNFLOWER->getData());
    AddFlower(recipes, 1, 19, Blocks::red_flower, FlowerBlock::Flower::LILY_OF_THE_VALLEY->getData());
    AddFlower(recipes, 2, 11, Blocks::double_plant, DoublePlantBlock::Variant::SUNFLOWER->getData());
    AddFlower(recipes, 2, 13, Blocks::double_plant, DoublePlantBlock::Variant::SYRINGA->getData());
    AddFlower(recipes, 2, 1, Blocks::double_plant, DoublePlantBlock::Variant::ROSE->getData());
    AddFlower(recipes, 2, 9, Blocks::double_plant, DoublePlantBlock::Variant::PAEONIA->getData());
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, 1), L"ig", Items::beetroot, L'D');

    for (int color = 0; color < 16; ++color)
    {
        recipes->addShapedRecipe(new ItemInstance(Blocks::carpet, 3, color), L"sczg", L"##", L'#',
                                 new ItemInstance(Blocks::wool, 1, color), L'D');
    }
    for (int dye = 0; dye < 20; ++dye)
    {
        recipes->addShapedRecipe(new ItemInstance(Blocks::carpet, 8, gDyeBlockColor114[dye]), L"sssczczg", L"###",
                                 L"#X#", L"###", L'#', new ItemInstance(Blocks::carpet, 1, 0), L'X', Dye(dye), L'D');
    }
    for (int dye = 0; dye < 20; ++dye)
    {
        recipes->addShapelessRecipe(new ItemInstance(Items::bed, 1, gDyeBlockColor114[dye]), L"zzgv", Dye(dye),
                                    new ItemInstance(Items::bed, 1, -1), L'X', eAward_ChangeOfSheets);
    }
}
#endif

void ClothDyeRecipes::addRecipes(Recipes* recipes)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        AddRecipes114(recipes);
        return;
    }
#endif
    for (int color = 0; color < 16; ++color)
    {
        if (color != DyeColor::WHITE->getBlockData())
        {
            recipes->addShapelessRecipe(new ItemInstance(Blocks::wool, 1, color), L"zzg",
                                        new ItemInstance(Items::dye, 1, 15 - color),
                                        new ItemInstance(Item::byBlock(Blocks::wool)), L'D');
        }
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_hardened_clay, 8, 15 - color), L"sssczczg", L"###",
                                 L"#X#", L"###", L'#', new ItemInstance(Blocks::hardened_clay), L'X',
                                 new ItemInstance(Items::dye, 1, color), L'D');
        recipes->addShapelessRecipe(
            new ItemInstance(Blocks::concrete_powder, 8, 15 - color), L"zzzzzzzzzg",
            new ItemInstance(Items::dye, 1, color), new ItemInstance(Blocks::gravel), new ItemInstance(Blocks::gravel),
            new ItemInstance(Blocks::gravel), new ItemInstance(Blocks::gravel), new ItemInstance(Blocks::sand),
            new ItemInstance(Blocks::sand), new ItemInstance(Blocks::sand), new ItemInstance(Blocks::sand), L'D');
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_glass, 8, 15 - color), L"sssczczg", L"###", L"#X#",
                                 L"###", L'#', new ItemInstance(Blocks::glass), L'X',
                                 new ItemInstance(Items::dye, 1, color), L'D');
        recipes->addShapedRecipe(new ItemInstance(Blocks::stained_glass_pane, 16, 15 - color), L"ssczg", L"###", L"###",
                                 L'#', new ItemInstance(Blocks::stained_glass, 1, 15 - color), L'D');
    }

    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::YELLOW->getItemData()), L"zg",
                                new ItemInstance(Blocks::yellow_flower, 1, FlowerBlock::Flower::DANDELION->getData()),
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::POPPY->getData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 3, DyeColor::WHITE->getItemData()), L"ig", Items::bone,
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 9, DyeColor::WHITE->getItemData()), L"tg",
                                Blocks::bone_block, L'D');

    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::PINK->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::ORANGE->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::YELLOW->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::LIME->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::GREEN->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::GRAY->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLACK->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::SILVER->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::GRAY->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 3, DyeColor::SILVER->getItemData()), L"zzzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLACK->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::LIGHT_BLUE->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLUE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::CYAN->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLUE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::GREEN->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::PURPLE->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLUE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::MAGENTA->getItemData()), L"zzg",
                                new ItemInstance(Items::dye, 1, DyeColor::PURPLE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::PINK->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 3, DyeColor::MAGENTA->getItemData()), L"zzzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLUE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::PINK->getItemData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 4, DyeColor::MAGENTA->getItemData()), L"zzzzg",
                                new ItemInstance(Items::dye, 1, DyeColor::BLUE->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()),
                                new ItemInstance(Items::dye, 1, DyeColor::WHITE->getItemData()), L"D");

    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::LIGHT_BLUE->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::BLUE_ORCHID->getData()),
                                L"D");
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::MAGENTA->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::ALLIUM->getData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::SILVER->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::HOUSTONIA->getData()),
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::RED_TULIP->getData()),
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::ORANGE->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::ORANGE_TULIP->getData()),
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::SILVER->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::WHITE_TULIP->getData()),
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::PINK->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::PINK_TULIP->getData()),
                                L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::SILVER->getItemData()), L"zg",
                                new ItemInstance(Blocks::red_flower, 1, FlowerBlock::Flower::OXEYE_DAISY->getData()),
                                L'D');
    recipes->addShapelessRecipe(
        new ItemInstance(Items::dye, 2, DyeColor::YELLOW->getItemData()), L"zg",
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::SUNFLOWER->getData()), L'D');
    recipes->addShapelessRecipe(
        new ItemInstance(Items::dye, 2, DyeColor::MAGENTA->getItemData()), L"zg",
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::SYRINGA->getData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 2, DyeColor::RED->getItemData()), L"zg",
                                new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::ROSE->getData()),
                                L'D');
    recipes->addShapelessRecipe(
        new ItemInstance(Items::dye, 2, DyeColor::PINK->getItemData()), L"zg",
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::PAEONIA->getData()), L'D');
    recipes->addShapelessRecipe(new ItemInstance(Items::dye, 1, DyeColor::RED->getItemData()), L"ig", Items::beetroot,
                                L'D');
    for (int color = 0; color < 16; ++color)
    {
        recipes->addShapedRecipe(new ItemInstance(Blocks::carpet, 3, color), L"sczg", L"##", L'#',
                                 new ItemInstance(Blocks::wool, 1, color), L'D');
    }
    for (int color = 0; color < 16; ++color)
    {
        recipes->addShapelessRecipe(new ItemInstance(Items::bed, 1, color), L"zzgv",
                                    new ItemInstance(Items::dye, 1, 15 - color), new ItemInstance(Items::bed, 1, -1),
                                    L'X', eAward_ChangeOfSheets);
    }
}
