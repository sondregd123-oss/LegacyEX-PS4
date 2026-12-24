#include "game/item/MapLockingRecipe.hpp"

#include "game/data/CompoundTag.hpp"
#include "game/item/CraftingContainer.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/MapItem.hpp"
#include "game/item/MapItemSavedData.hpp"
#include "game/world/block/Blocks.hpp"

MapLockingRecipe::~MapLockingRecipe()
{
}

bool MapLockingRecipe::matches(boost::shared_ptr<CraftingContainer> craftingContainer, Level* level)
{
    not_null_ptr<ItemInstance> map = ItemInstance::EMPTY;
    bool glassPane = false;
    for (unsigned int i = 0; i < craftingContainer->getContainerSize(); ++i)
    {
        not_null_ptr<ItemInstance> item = craftingContainer->getItem(i);
        if (item->isEmpty())
            continue;
        if (item->getItem() == Items::filledMap)
        {
            if (!map->isEmpty())
                return false;
            map = item;
        }
        else if (item->getItem() == Item::byBlock(Blocks::glass_pane))
            glassPane = true;
        else
            return false;
    }
    if (map->isEmpty() || !glassPane)
        return false;
    return MapItem::getSavedDataIfExists(map->getAuxValue(), level) != NULL;
}

not_null_ptr<ItemInstance> MapLockingRecipe::assemble(boost::shared_ptr<CraftingContainer> craftingContainer)
{
    not_null_ptr<ItemInstance> map = ItemInstance::EMPTY;
    for (unsigned int i = 0; i < craftingContainer->getContainerSize() && map->isEmpty(); ++i)
    {
        not_null_ptr<ItemInstance> item = craftingContainer->getItem(i);
        if (!item->isEmpty() && item->getItem() == Items::filledMap)
            map = item;
    }
    not_null_ptr<ItemInstance> result = map->copy();
    if (!result->isEmpty() && result->getTag() == NULL)
        result->setTag(new CompoundTag());
    return result;
}

int MapLockingRecipe::size()
{
    return 9;
}

ItemInstance* MapLockingRecipe::getResultItem()
{
    return ItemInstance::EMPTY.get();
}

ItemInstance* MapLockingRecipe::getIngredientItem(int, int)
{
    return ItemInstance::EMPTY.get();
}

NonNullList<not_null_ptr<ItemInstance> > MapLockingRecipe::getRemainingItems(
    boost::shared_ptr<CraftingContainer> craftingContainer)
{
    NonNullList<not_null_ptr<ItemInstance> > result = NonNullList<not_null_ptr<ItemInstance> >::withSize(
        craftingContainer->getContainerSize(), ItemInstance::EMPTY);
    for (unsigned int i = 0; i < result.size(); ++i)
    {
        not_null_ptr<ItemInstance> item = craftingContainer->getItem(i);
        if (!item->isEmpty() && item->getItem()->hasCraftingRemainingItem())
            result.set(i, not_null_ptr<ItemInstance>(new ItemInstance(item->getItem()->getCraftingRemainingItem())));
    }
    return result;
}

Recipe::_eGroupType MapLockingRecipe::getGroup()
{
    return eGroupType_None;
}

bool MapLockingRecipe::recipeRequires(int)
{
    return false;
}

void MapLockingRecipe::recipeRequires(INGREDIENTS_REQUIRED*)
{
}

boost::shared_ptr<CraftingContainer> MapLockingRecipe::generateExpectedCraftSlots()
{
    return boost::shared_ptr<CraftingContainer>();
}
