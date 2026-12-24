#include "game/ui/CartographyMenu.hpp"

#include "game/core/SharedConstants.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/CraftingContainer.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/MapItem.hpp"
#include "game/item/MapItemSavedData.hpp"
#include "game/item/Recipes.hpp"
#include "game/item/ResultContainer.hpp"
#include "game/network/net_minecraft_world_inventory__ContainerListener.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelEvent.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/generation/Player.hpp"

static bool isGlassPane(not_null_ptr<ItemInstance> item)
{
    return item->getItem() == Item::byBlock(Blocks::glass_pane);
}

CartographyMenu::CartographyMenu(boost::shared_ptr<Inventory> inventory, Level* level, const BlockPos& pos,
                                 boost::shared_ptr<Player> player)
    : AbstractContainerMenu(),
      mResultSlots(),
      mInputSlots(),
      mPos(),
      mItemName(L""),
      mPlayer()
{
    mResultSlots = boost::shared_ptr<ResultContainer>(new ResultContainer());
    mInputSlots = boost::shared_ptr<CartographyContainer>(new CartographyContainer(this));
    mData = 0;
    mItemNameCensored = false;
    mLevel = level;
    mPos = pos;
    mPlayer = player;

    addSlot(new MapSlot(mInputSlots, 0, 27, 47));
    addSlot(new AdditionalSlot(mInputSlots, 1, 76, 47));
    addSlot(new ResultSlot(this, pos, mResultSlots, 2, 134, 47));

    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 9; ++column)
        {
            addSlot(new Slot(inventory, column + row * 9 + 9, 8 + column * 18, 84 + row * 18));
        }
    }
    for (int column = 0; column < 9; ++column)
    {
        addSlot(new Slot(inventory, column, 8 + column * 18, 142));
    }
}

void CartographyMenu::setupResult()
{
    not_null_ptr<ItemInstance> map = mInputSlots->getItem(0);
    not_null_ptr<ItemInstance> additional = mInputSlots->getItem(1);
    mResultSlots->setItem(0, ItemInstance::EMPTY);

    bool useRecipe = true;
    if (!map->isEmpty())
    {
        if (additional->isEmpty() && (map->getItem() == Items::filledMap || map->getItem() == Items::map))
            useRecipe = false;
    }
    else if (!isGlassPane(additional))
    {
        map = additional;
        additional = ItemInstance::EMPTY;
    }

    not_null_ptr<ItemInstance> result = map->copy();
    boost::shared_ptr<CraftingContainer> grid(new CraftingContainer(NULL, 3, 3));
    grid->setItem(0, map);
    if (isGlassPane(additional))
    {
        boost::shared_ptr<MapItemSavedData> data = MapItem::getSavedDataIfExists(map->getAuxValue(), mPlayer->mLevel);
        if (!data || data->mLocked)
        {
            result = ItemInstance::EMPTY;
            useRecipe = false;
        }
    }
    grid->setItem(1, additional);
    if (useRecipe)
        result = Recipes::getInstance()->getItemFor(grid, mLevel, NULL, Recipes::eRecipeCategory_Cartography);

    if (!result->isEmpty())
    {
        if (mItemName.empty())
        {
            if (map->hasCustomHoverName())
                result->resetHoverName();
        }
        else if (mItemName != map->getHoverName())
        {
            result->setHoverName(mItemName);
            result->setCensorshipInfo(mPlayer->getUUID(), mItemNameCensored);
        }
    }
    mResultSlots->setItem(0, result);
    broadcastChanges();
}

void CartographyMenu::setItemName(const std::wstring& name, bool censored)
{
    mItemName = name;
    mItemNameCensored = censored;
    if (getSlot(2)->hasItem())
    {
        not_null_ptr<ItemInstance> result = getSlot(2)->getItem();
        if (name.empty())
            result->resetHoverName();
        else
        {
            result->setHoverName(mItemName);
            result->setCensorshipInfo(mPlayer->getUUID(), censored);
        }
    }
    setupResult();
}

void CartographyMenu::addSlotListener(net_minecraft_world_inventory::ContainerListener* listener)
{
    AbstractContainerMenu::addSlotListener(listener);
    listener->setContainerData(this, 0, mData);
}

void CartographyMenu::setData(int id, int value)
{
    if (id == 0)
        mData = value;
}

void CartographyMenu::removed(boost::shared_ptr<Player> player)
{
    AbstractContainerMenu::removed(player);
    if (mLevel->mIsClientSide)
        return;
    clearContainer(player, mLevel, mInputSlots);
}

bool CartographyMenu::stillValid(boost::shared_ptr<Player> player)
{
    if (mLevel->getBlockState(mPos)->getBlock() != Blocks::cartography_table)
        return false;
    return player->distanceAsIfHitscanned(mPos, *player->mBoundingBox)
           <= SharedConstants::CONTAINER_INTERACT_DISTANCE_SQR;
}

not_null_ptr<ItemInstance> CartographyMenu::quickMoveStack(boost::shared_ptr<Player> player, int index)
{
    not_null_ptr<ItemInstance> clicked = ItemInstance::EMPTY;
    Slot* slot = m_slots.at(index);
    if (slot == NULL || !slot->hasItem())
        return clicked;

    not_null_ptr<ItemInstance> stack = slot->getItem();
    Item* item = stack->getItem();
    clicked = stack->copy();
    if (index == 2)
    {
        if (isGlassPane(mInputSlots->getItem(1)))
        {
            not_null_ptr<ItemInstance> locked = MapItem::lockMap(player, mLevel, mInputSlots->getItem(0));
            if (!locked->isEmpty())
            {
                locked->setCount(1);
                clicked = locked;
            }
        }
        item->onCraftedBy(stack, mLevel, player);
        if (!moveItemStackTo(stack, 3, 39, true, true, true))
            return ItemInstance::EMPTY;
        slot->onQuickCraft(stack, clicked);
    }
    else
    {
        bool moved;
        if (index < 2)
            moved = moveItemStackTo(stack, 3, 39, false, true, true);
        else if (item == Items::filledMap)
            moved = moveItemStackTo(stack, 0, 1, false, true, true);
        else if (item == Items::paper || item == Items::map || isGlassPane(stack))
            moved = moveItemStackTo(stack, 1, 2, false, true, true);
        else if (index - 3 <= 35)
            moved = moveItemStackTo(stack, 0, 2, false, true, true);
        else
            moved = false;
        if (!moved)
            return ItemInstance::EMPTY;
    }

    if (stack->isEmpty())
        slot->set(ItemInstance::EMPTY);
    slot->setChanged();
    if (stack->getCount() == clicked->getCount())
        return ItemInstance::EMPTY;
    slot->onTake(player, stack);
    return clicked;
}

CartographyMenu::CartographyContainer::CartographyContainer(CartographyMenu* menu)
    : SimpleContainer(IDS_REPAIR_AND_NAME, std::wstring(L""), true, 2),
      mMenu(menu)
{
}

void CartographyMenu::CartographyContainer::setChanged()
{
    SimpleContainer::setChanged();
    mMenu->slotsChanged();
    mMenu->setupResult();
}

CartographyMenu::MapSlot::MapSlot(boost::shared_ptr<Container> container, int index, int x, int y)
    : Slot(container, index, x, y)
{
}

bool CartographyMenu::MapSlot::mayPlace(not_null_ptr<ItemInstance> item)
{
    return item->getItem() == Items::filledMap || item->getItem() == Items::paper;
}

int CartographyMenu::MapSlot::getMaxStackSize()
{
    return 1;
}

CartographyMenu::AdditionalSlot::AdditionalSlot(boost::shared_ptr<Container> container, int index, int x, int y)
    : Slot(container, index, x, y)
{
}

bool CartographyMenu::AdditionalSlot::mayPlace(not_null_ptr<ItemInstance> item)
{
    return item->getItem() == Items::map || item->getItem() == Items::paper || isGlassPane(item);
}

CartographyMenu::ResultSlot::ResultSlot(CartographyMenu* menu, const BlockPos& pos,
                                        boost::shared_ptr<Container> container, int index, int x, int y)
    : Slot(container, index, x, y),
      mMenu(menu),
      mPos(pos)
{
}

not_null_ptr<ItemInstance> CartographyMenu::ResultSlot::onTake(boost::shared_ptr<Player> player,
                                                              not_null_ptr<ItemInstance> item)
{
    not_null_ptr<ItemInstance> taken = item;
    if (!mMenu->mLevel->mIsClientSide && isGlassPane(mMenu->mInputSlots->getItem(1)))
        taken = MapItem::lockMap(player, player->mLevel, taken);
    if (mMenu->mInputSlots->getItem(0)->getItem() == Items::filledMap
        && mMenu->mInputSlots->getItem(1)->getItem() == Items::paper)
        taken = MapItem::takeScaledMap(player, player->mLevel, taken);

    not_null_ptr<ItemInstance> map = mMenu->mInputSlots->getItem(0);
    map->shrink(1);
    mMenu->mInputSlots->setItem(0, map);
    not_null_ptr<ItemInstance> additional = mMenu->mInputSlots->getItem(1);
    additional->shrink(1);
    mMenu->mInputSlots->setItem(1, additional);

    if (!mMenu->mLevel->mIsClientSide)
        mMenu->mLevel->levelEvent(LevelEvent::CARTOGRAPHY_TABLE_TAKE_RESULT, mPos, 0);
    return taken;
}

bool CartographyMenu::ResultSlot::mayPlace(not_null_ptr<ItemInstance>)
{
    return false;
}

bool CartographyMenu::ResultSlot::mayCombine(not_null_ptr<ItemInstance>)
{
    return false;
}
