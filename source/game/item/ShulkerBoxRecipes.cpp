#include "game/item/ShulkerBoxRecipes.hpp"

#include "game/core/ShulkerBoxColoring.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/Recipes.hpp"
#include "game/world/block/Blocks.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

void ShulkerBoxRecipes::addRecipes(Recipes* recipes)
{
#ifdef MINECRAFT_PC
    Block* craftedBox = PcUpdate114Enabled() ? Blocks::undyed_shulker_box : Blocks::purple_shulker_box;
    recipes->addShapedRecipe(new ItemInstance(craftedBox), L"ssscictg", L"-", L"#", L"-", L'-', Items::shulkerShell,
                             L'#', Blocks::chest, L'S');
#else
    recipes->addShapedRecipe(new ItemInstance(Blocks::purple_shulker_box), L"ssscictg", L"-", L"#", L"-", L'-',
                             Items::shulkerShell, L'#', Blocks::chest, L'S');
#endif
    ShulkerBoxColoring* coloring = new ShulkerBoxColoring();
    coloring->mDisplayInSimpleCrafting = false;
    recipes->addCustomRecipe(coloring, Recipes::eRecipeCategory_Crafting);
}
