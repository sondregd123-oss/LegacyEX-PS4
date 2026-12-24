#ifndef GAME_UI_LECTERNMENU_HPP
#define GAME_UI_LECTERNMENU_HPP

#include <boost/shared_ptr.hpp>

#include "game/ui/AbstractContainerMenu.hpp"

class Container;
class Player;

namespace net_minecraft_world_inventory
{
class ContainerListener;
}

class LecternMenu : public AbstractContainerMenu
{
public:
    LecternMenu(boost::shared_ptr<Container> lectern);

    virtual void addSlotListener(net_minecraft_world_inventory::ContainerListener* listener);
    virtual void broadcastChanges();
    virtual bool clickMenuButton(boost::shared_ptr<Player> player, int id);
    virtual void setData(int id, int value);
    virtual bool stillValid(boost::shared_ptr<Player> player);

private:
    boost::shared_ptr<Container> mLectern;
    int mLastPage;
};

#endif
