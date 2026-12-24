#include "game/ui/GrindstoneMenu.hpp"

#include <boost/unordered_map.hpp>

#include "game/core/SharedConstants.hpp"
#include "game/core/StringIds.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/item/Enchantment.hpp"
#include "game/item/EnchantmentHelper.hpp"
#include "game/item/Enchantments.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/ResultContainer.hpp"
#include "game/network/net_minecraft_world_inventory__ContainerListener.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelEvent.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/generation/Player.hpp"
#include "game/core/GenericStats.hpp"

GrindstoneMenu::GrindstoneMenu(boost::shared_ptr<Inventory> inventory, Level* level, const BlockPos& pos,
                               boost::shared_ptr<Player> player)
    : AbstractContainerMenu(),
      mResultSlots(),
      mInputSlots(),
      mPos(),
      mPlayer()
{
    mResultSlots = boost::shared_ptr<ResultContainer>(new ResultContainer());
    mInputSlots = boost::shared_ptr<GrindstoneContainer>(new GrindstoneContainer(this));
    mCost = 0;
    mLevel = level;
    mPos = pos;
    mPlayer = player;

    addSlot(new InputSlot(mInputSlots, 0, 27, 47));
    addSlot(new InputSlot(mInputSlots, 1, 76, 47));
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

void GrindstoneMenu::createResult()
{
    not_null_ptr<ItemInstance> first = mInputSlots->getItem(0);
    not_null_ptr<ItemInstance> second = mInputSlots->getItem(1);
    if ((first->isEmpty() && second->isEmpty()) || first->getCount() > 1 || second->getCount() > 1)
    {
        mResultSlots->setItem(0, ItemInstance::EMPTY);
        return;
    }

    bool both = !first->isEmpty() && !second->isEmpty();
    not_null_ptr<ItemInstance> result = (!first->isEmpty() ? first : second)->copy();
    if (result->hasTag() && result->getTag()->contains(L"ench"))
        result->getTag()->remove(L"ench");

    if (!both)
    {
        if (result->getItem() == Items::enchantedBook)
            result = not_null_ptr<ItemInstance>(new ItemInstance(Items::book));
    }
    else
    {
        if (first->getItem() != second->getItem() || !first->isDamageableItem() || !second->isDamageableItem())
        {
            mResultSlots->setItem(0, ItemInstance::EMPTY);
            return;
        }
        int maxDamage = result->getMaxDamage();
        int damage = first->getDamageValue() + second->getDamageValue() - maxDamage - maxDamage / 20;
        result->setAuxValue(damage < 0 ? 0 : damage);
    }

    if (EnchantmentHelper::hasBindingCurse(first) || EnchantmentHelper::hasBindingCurse(second))
        result->enchant(Enchantments::BINDING_CURSE, 1);
    if (EnchantmentHelper::hasVanishingCurse(first) || EnchantmentHelper::hasVanishingCurse(second))
        result->enchant(Enchantments::VANISHING_CURSE, 1);

    mResultSlots->setItem(0, result);
    broadcastChanges();
}

void GrindstoneMenu::addSlotListener(net_minecraft_world_inventory::ContainerListener* listener)
{
    AbstractContainerMenu::addSlotListener(listener);
    listener->setContainerData(this, 0, mCost);
}

void GrindstoneMenu::setData(int id, int value)
{
    if (id == 0)
        mCost = value;
}

void GrindstoneMenu::removed(boost::shared_ptr<Player> player)
{
    AbstractContainerMenu::removed(player);
    if (mLevel->mIsClientSide)
        return;
    clearContainer(player, mLevel, mInputSlots);
}

bool GrindstoneMenu::stillValid(boost::shared_ptr<Player> player)
{
    if (mLevel->getBlockState(mPos)->getBlock() != Blocks::grindstone)
        return false;
    return player->distanceAsIfHitscanned(mPos, *player->mBoundingBox)
           <= SharedConstants::CONTAINER_INTERACT_DISTANCE_SQR;
}

not_null_ptr<ItemInstance> GrindstoneMenu::quickMoveStack(boost::shared_ptr<Player> player, int index)
{
    not_null_ptr<ItemInstance> clicked = ItemInstance::EMPTY;
    Slot* slot = m_slots.at(index);
    if (slot == NULL || !slot->hasItem())
        return clicked;

    Slot* firstInput = m_slots.at(0);
    Slot* secondInput = m_slots.at(1);
    not_null_ptr<ItemInstance> stack = slot->getItem();
    clicked = stack->copy();
    if (index == 2)
    {
        if (!moveItemStackTo(stack, 3, 39, true, true, true))
            return ItemInstance::EMPTY;
        slot->onQuickCraft(stack, clicked);
    }
    else if (index < 2)
    {
        if (!moveItemStackTo(stack, 3, 39, false, true, true))
            return ItemInstance::EMPTY;
    }
    else
    {
        bool toInputs = firstInput->mayPlace(stack) && (!firstInput->hasItem() || !secondInput->hasItem());
        bool moved;
        if (toInputs)
            moved = moveItemStackTo(stack, 0, 2, false, true, true);
        else if (index < 30)
            moved = moveItemStackTo(stack, 30, 39, false, true, true);
        else if (index < 39)
            moved = moveItemStackTo(stack, 3, 30, false, true, true);
        else
            moved = false;
        if (!moved)
            return ItemInstance::EMPTY;
    }

    if (stack->isEmpty())
        slot->set(ItemInstance::EMPTY);
    else
        slot->setChanged();
    if (stack->getCount() == clicked->getCount())
        return ItemInstance::EMPTY;
    slot->onTake(player, stack);
    return clicked;
}

GrindstoneMenu::GrindstoneContainer::GrindstoneContainer(GrindstoneMenu* menu)
    : SimpleContainer(IDS_REPAIR_AND_DISENCHANT, std::wstring(L""), true, 2),
      mMenu(menu)
{
}

void GrindstoneMenu::GrindstoneContainer::setChanged()
{
    SimpleContainer::setChanged();
    mMenu->createResult();
}

GrindstoneMenu::InputSlot::InputSlot(boost::shared_ptr<Container> container, int index, int x, int y)
    : Slot(container, index, x, y)
{
}

bool GrindstoneMenu::InputSlot::mayPlace(not_null_ptr<ItemInstance> item)
{
    return item->isEnchanted() || item->isDamageableItem() || item->getItem() == Items::enchantedBook;
}

int GrindstoneMenu::InputSlot::getMaxStackSize()
{
    return 1;
}

GrindstoneMenu::ResultSlot::ResultSlot(GrindstoneMenu* menu, const BlockPos& pos, boost::shared_ptr<Container> container,
                                       int index, int x, int y)
    : Slot(container, index, x, y),
      mMenu(menu),
      mPos(pos)
{
}

int GrindstoneMenu::ResultSlot::getExperienceFrom(int index, bool* found)
{
    not_null_ptr<ItemInstance> input = mMenu->mInputSlots->getItem(index);
    if (!input->isEnchanted() && input->getItem() != Items::enchantedBook)
        return 0;
    int experience = 0;
    boost::unordered_map<Enchantment*, int>* enchantments = EnchantmentHelper::getEnchantments(input);
    for (boost::unordered_map<Enchantment*, int>::iterator it = enchantments->begin(); it != enchantments->end(); ++it)
    {
        if (it->first->isCurse())
            continue;
        experience += it->first->getMinCost(it->second);
        *found = true;
    }
    delete enchantments;
    return experience;
}

not_null_ptr<ItemInstance> GrindstoneMenu::ResultSlot::onTake(boost::shared_ptr<Player> player,
                                                             not_null_ptr<ItemInstance> item)
{
    if (!player->mAbilities.mInstabuild)
    {
        bool found = false;
        int experience = getExperienceFrom(0, &found);
        experience += getExperienceFrom(1, &found);
#ifdef MINECRAFT_PC
        if (found)
            player->awardStat(GenericStats::disenchanted(), GenericStats::param_noArgs());
#endif
        player->increaseXp(experience);
    }
    mMenu->mInputSlots->setItem(0, ItemInstance::EMPTY);
    mMenu->mInputSlots->setItem(1, ItemInstance::EMPTY);
    if (!mMenu->mLevel->mIsClientSide)
        mMenu->mLevel->levelEvent(LevelEvent::GRINDSTONE_USE, mPos, 0);
    return item;
}

bool GrindstoneMenu::ResultSlot::mayPlace(not_null_ptr<ItemInstance>)
{
    return false;
}

bool GrindstoneMenu::ResultSlot::mayPickup(boost::shared_ptr<Player> player)
{
    if (!player->mAbilities.mInstabuild && player->mExperienceLevel < mMenu->mCost)
        return false;
    return hasItem();
}

bool GrindstoneMenu::ResultSlot::mayCombine(not_null_ptr<ItemInstance>)
{
    return false;
}
