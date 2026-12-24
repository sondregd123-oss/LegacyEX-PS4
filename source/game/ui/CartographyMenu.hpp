#ifndef GAME_UI_CARTOGRAPHYMENU_HPP
#define GAME_UI_CARTOGRAPHYMENU_HPP

#include <string>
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

class CartographyMenu : public AbstractContainerMenu
{
public:
    class CartographyContainer : public SimpleContainer
    {
    public:
        CartographyContainer(CartographyMenu* menu);
        virtual void setChanged();

    private:
        CartographyMenu* mMenu;
    };

    class MapSlot : public Slot
    {
    public:
        MapSlot(boost::shared_ptr<Container> container, int index, int x, int y);
        virtual bool mayPlace(not_null_ptr<ItemInstance> item);
        virtual int getMaxStackSize();
    };

    class AdditionalSlot : public Slot
    {
    public:
        AdditionalSlot(boost::shared_ptr<Container> container, int index, int x, int y);
        virtual bool mayPlace(not_null_ptr<ItemInstance> item);
    };

    class ResultSlot : public Slot
    {
    public:
        ResultSlot(CartographyMenu* menu, const BlockPos& pos, boost::shared_ptr<Container> container, int index,
                   int x, int y);
        virtual not_null_ptr<ItemInstance> onTake(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> item);
        virtual bool mayPlace(not_null_ptr<ItemInstance> item);
        virtual bool mayCombine(not_null_ptr<ItemInstance> item);

    private:
        CartographyMenu* mMenu;
        BlockPos mPos;
    };

    CartographyMenu(boost::shared_ptr<Inventory> inventory, Level* level, const BlockPos& pos,
                    boost::shared_ptr<Player> player);

    void setupResult();
    void setItemName(const std::wstring& name, bool censored);
    virtual void addSlotListener(net_minecraft_world_inventory::ContainerListener* listener);
    virtual not_null_ptr<ItemInstance> quickMoveStack(boost::shared_ptr<Player> player, int index);
    virtual void removed(boost::shared_ptr<Player> player);
    virtual void setData(int id, int value);
    virtual bool stillValid(boost::shared_ptr<Player> player);

    boost::shared_ptr<Container> mResultSlots;
    boost::shared_ptr<Container> mInputSlots;
    Level* mLevel;
    BlockPos mPos;
    int mData;
    std::wstring mItemName;
    bool mItemNameCensored;
    boost::shared_ptr<Player> mPlayer;
};

#endif
