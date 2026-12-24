#ifndef GAME_WORLD_BLOCK_CAMPFIREBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_CAMPFIREBLOCKENTITY_HPP

#include <boost/shared_ptr.hpp>

#include "game/item/ItemInstance.hpp"
#include "game/world/block/BlockEntity.hpp"

class CompoundTag;
class Level;
class Packet;

class CampfireBlockEntity : public BlockEntity
{
public:
    static const int SLOTS = 4;
    static const int COOK_TIME = 600;

    CampfireBlockEntity();

    static BlockEntity* create();
    virtual boost::shared_ptr<BlockEntity> clone();
    virtual void tick();
    virtual void load(CompoundTag* tag);
    virtual CompoundTag* save(CompoundTag* tag);
    virtual void setChanged();
    virtual boost::shared_ptr<Packet> getUpdatePacket();
    virtual CompoundTag* getUpdateTag();
    virtual uint64_t GetType();

    not_null_ptr<ItemInstance> getItem(int slot);
    bool hasEmptySlot();
    bool placeFood(not_null_ptr<ItemInstance> item);
    void removeItem(int slot);
    void dropContents(Level* level);

private:
    void cook(Level* level, int slot);

    not_null_ptr<ItemInstance> mItems[SLOTS];
    int mCookingTime[SLOTS];
    bool mWasLit;
    int mSmokeInterval;
};

#endif
