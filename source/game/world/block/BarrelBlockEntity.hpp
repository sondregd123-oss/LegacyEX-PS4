#ifndef GAME_WORLD_BLOCK_BARRELBLOCKENTITY_HPP
#define GAME_WORLD_BLOCK_BARRELBLOCKENTITY_HPP

#include "game/world/block/ChestBlockEntity.hpp"

class BarrelBlockEntity : public ChestBlockEntity
{
public:
    BarrelBlockEntity();

    static BlockEntity* create();
    virtual void startOpen(boost::shared_ptr<Player> player);
    virtual void stopOpen(boost::shared_ptr<Player> player);
    virtual int getTypeId(bool large);
    virtual void playOpenSound(Level* level);
    virtual void playCloseSound(Level* level);
    virtual uint64_t GetType();

private:
    static void setOpen(bool open, Level* level, const BlockPos& pos);
};

#endif
