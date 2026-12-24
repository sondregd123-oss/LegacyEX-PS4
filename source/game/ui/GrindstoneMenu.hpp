#ifndef GAME_UI_GRINDSTONEMENU_HPP
#define GAME_UI_GRINDSTONEMENU_HPP

#include <boost/enable_shared_from_this.hpp>
#include <boost/shared_ptr.hpp>

#include "game/core/Slot.hpp"
#include "game/item/SimpleContainer.hpp"
#include "game/ui/AbstractContainerMenu.hpp"
#include "game/world/block/BlockPos.hpp"

class Inventory;
class Level;
class Player;

namespace net_minecraft_world_inventory
{
class ContainerListener;
}

class GrindstoneMenu : public AbstractContainerMenu
{
public:
    class GrindstoneContainer : public SimpleContainer, public boost::enable_shared_from_this<GrindstoneContainer>
    {
    public:
        GrindstoneContainer(GrindstoneMenu* menu);
        virtual void setChanged();

    private:
        GrindstoneMenu* mMenu;
    };

    class InputSlot : public Slot
    {
    public:
        InputSlot(boost::shared_ptr<Container> container, int index, int x, int y);
        virtual bool mayPlace(not_null_ptr<ItemInstance> item);
        virtual int getMaxStackSize();
    };

    class ResultSlot : public Slot
    {
    public:
        ResultSlot(GrindstoneMenu* menu, const BlockPos& pos, boost::shared_ptr<Container> container, int index, int x,
                   int y);
        virtual not_null_ptr<ItemInstance> onTake(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> item);
        virtual bool mayPlace(not_null_ptr<ItemInstance> item);
        virtual bool mayPickup(boost::shared_ptr<Player> player);
        virtual bool mayCombine(not_null_ptr<ItemInstance> item);

    private:
        int getExperienceFrom(int index, bool* found);

        GrindstoneMenu* mMenu;
        BlockPos mPos;
    };

    GrindstoneMenu(boost::shared_ptr<Inventory> inventory, Level* level, const BlockPos& pos,
                   boost::shared_ptr<Player> player);

    void createResult();
    virtual void addSlotListener(net_minecraft_world_inventory::ContainerListener* listener);
    virtual not_null_ptr<ItemInstance> quickMoveStack(boost::shared_ptr<Player> player, int index);
    virtual void removed(boost::shared_ptr<Player> player);
    virtual void setData(int id, int value);
    virtual bool stillValid(boost::shared_ptr<Player> player);

    boost::shared_ptr<Container> mResultSlots;
    boost::shared_ptr<Container> mInputSlots;
    Level* mLevel;
    BlockPos mPos;
    int mCost;
    boost::shared_ptr<Player> mPlayer;
};

#endif
