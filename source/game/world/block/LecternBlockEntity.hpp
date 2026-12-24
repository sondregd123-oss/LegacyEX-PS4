#ifndef GAME_WORLD_BLOCK_LECTERNBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_LECTERNBLOCKENTITY_HPP

#include <string>
#include <boost/shared_ptr.hpp>

#include "game/core/CensoredString.hpp"
#include "game/item/not_null_ptr.hpp"
#include "game/world/block/LockableContainerBlockEntity.hpp"

class AbstractContainerMenu;
class CompoundTag;
class Inventory;
class ItemInstance;
class Packet;
class Player;

class LecternBlockEntity : public LockableContainerBlockEntity
{
public:
    LecternBlockEntity();
    virtual ~LecternBlockEntity();

    static BlockEntity* create();
    virtual uint64_t GetType();

    not_null_ptr<ItemInstance> getBook();
    void setBook(not_null_ptr<ItemInstance> book, boost::shared_ptr<Player> player);
    int getPage();
    void setPage(int page);
    int getRedstoneSignal();

    virtual unsigned int getContainerSize();
    virtual bool isEmpty();
    virtual not_null_ptr<ItemInstance> getItem(unsigned int slot);
    virtual not_null_ptr<ItemInstance> removeItem(unsigned int slot, int count);
    virtual not_null_ptr<ItemInstance> removeItemNoUpdate(int slot);
    virtual void setItem(unsigned int slot, not_null_ptr<ItemInstance> item);
    virtual std::wstring getName();
    virtual std::wstring getCustomName();
    virtual bool hasCustomName();
    virtual std::wstring getDisplayName();
    virtual int getMaxStackSize();
    virtual void setChanged();
    virtual bool stillValid(boost::shared_ptr<Player> player);
    virtual void startOpen(boost::shared_ptr<Player> player);
    virtual void stopOpen(boost::shared_ptr<Player> player);
    virtual bool canPlaceItem(int slot, not_null_ptr<ItemInstance> item);
    virtual int getContainerData(int id);
    virtual void setContainerData(int id, int value);
    virtual int getContainerDataCount();
    virtual void clearContent();
    virtual int getTypeId(bool large);
    virtual AbstractContainerMenu* createMenu(boost::shared_ptr<Inventory> inventory, boost::shared_ptr<Player> player);
    virtual InteractionObject::NameData GetNetworkNameData();

    virtual void load(CompoundTag* tag);
    virtual CompoundTag* save(CompoundTag* tag);
    virtual void tick();
    virtual boost::shared_ptr<Packet> getUpdatePacket();
    virtual CompoundTag* getUpdateTag();
    virtual boost::shared_ptr<BlockEntity> clone();

private:
    not_null_ptr<ItemInstance> resolveBook(not_null_ptr<ItemInstance> book, boost::shared_ptr<Player> player);
    void onBookItemRemove();

    not_null_ptr<ItemInstance> mBook;
    int mPage;
    int mPageCount;
    boost::shared_ptr<CensoredString> mName;
};

#endif
