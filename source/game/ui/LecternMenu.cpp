#include "game/ui/LecternMenu.hpp"

#include "game/core/Slot.hpp"
#include "game/item/Container.hpp"
#include "game/network/net_minecraft_world_inventory__ContainerListener.hpp"
#include "game/world/generation/Player.hpp"

LecternMenu::LecternMenu(boost::shared_ptr<Container> lectern) : AbstractContainerMenu(), mLectern(lectern)
{
    mLastPage = mLectern->getContainerData(0);
    addSlot(new Slot(mLectern, 0, 0, 0));
}

void LecternMenu::addSlotListener(net_minecraft_world_inventory::ContainerListener* listener)
{
    AbstractContainerMenu::addSlotListener(listener);
    listener->setAllContainerData(this, mLectern);
}

void LecternMenu::broadcastChanges()
{
    AbstractContainerMenu::broadcastChanges();
    int page = mLectern->getContainerData(0);
    for (unsigned int i = 0; i < m_listeners.size(); i++)
    {
        if (mLastPage != page)
            m_listeners[i]->setContainerData(this, 0, page);
    }
    mLastPage = page;
}

bool LecternMenu::clickMenuButton(boost::shared_ptr<Player> player, int id)
{
    if (!stillValid(player))
        return false;
    if (id == 1)
        setData(0, mLectern->getContainerData(0) + 1);
    else if (id == 0)
        setData(0, mLectern->getContainerData(0) - 1);
    else
        return false;
    return true;
}

void LecternMenu::setData(int id, int value)
{
    mLectern->setContainerData(id, value);
}

bool LecternMenu::stillValid(boost::shared_ptr<Player> player)
{
    return mLectern->stillValid(player);
}
