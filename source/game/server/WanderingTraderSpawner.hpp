#ifndef GAME_SERVER_WANDERINGTRADERSPAWNER_HPP
#define GAME_SERVER_WANDERINGTRADERSPAWNER_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/world/block/BlockPos.hpp"

class CompoundTag;

class Player;
class ServerLevel;
class WanderingTrader;

class WanderingTraderSpawner
{
public:
    explicit WanderingTraderSpawner(ServerLevel* level);

    void tick();
    void load(CompoundTag* tag);
    void save(CompoundTag* tag);

private:
    boost::shared_ptr<Player> pickPlayer();
    boost::shared_ptr<WanderingTrader> getTrader();
    bool isTraderAlone();
    BlockPos findSpawnPos(const BlockPos& playerPos);
    BlockPos findFallbackPos(const BlockPos& playerPos);
    BlockPos findStandingPos(const BlockPos& pos);
    BlockPos findGroundAbove(const BlockPos& pos);
    BlockPos findGroundBelow(const BlockPos& pos);
    void trySpawn(const BlockPos& pos);

    ServerLevel* mLevel;
    long long mNextCheck;
    bool mSpawning;
    int mFailedRolls;
    std::wstring mTraderUuid;
};

#endif
