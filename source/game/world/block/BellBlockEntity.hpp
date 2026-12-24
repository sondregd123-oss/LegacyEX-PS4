#ifndef GAME_WORLD_BLOCK_BELLBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_BELLBLOCKENTITY_HPP

#include <boost/shared_ptr.hpp>

#include "game/world/block/BlockEntity.hpp"

class CompoundTag;
class Direction;
class Level;
class Packet;

class BellBlockEntity : public BlockEntity
{
public:
    static const int RING_TICKS = 50;
    static const int VILLAGER_COOLDOWN = 300;

    BellBlockEntity();

    static BlockEntity* create();
    virtual boost::shared_ptr<BlockEntity> clone();
    virtual void tick();
    virtual void load(CompoundTag* tag);
    virtual CompoundTag* save(CompoundTag* tag);
    virtual boost::shared_ptr<Packet> getUpdatePacket();
    virtual CompoundTag* getUpdateTag();
    virtual uint64_t GetType();

    void ring(const Direction* direction, Level* level, bool byPlayer);

    int getTicks() const { return mTicks; }
    bool isShaking() const { return mShaking; }
    const Direction* getClickDirection() const { return mClickDirection; }

private:
    int mTicks;
    bool mShaking;
    const Direction* mClickDirection;
    float mXRot;
    float mZRot;
    bool mPowered;
    int mVillagerCooldown;
};

#endif
