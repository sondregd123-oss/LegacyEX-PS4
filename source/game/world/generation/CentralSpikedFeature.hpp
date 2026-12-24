#ifndef GAME_WORLD_GENERATION_CENTRALSPIKEDFEATURE_HPP
#define GAME_WORLD_GENERATION_CENTRALSPIKEDFEATURE_HPP

#include "game/world/generation/Feature.hpp"

class Block;
class BlockPos;
class Level;
class Random;

class CentralSpikedFeature : public Feature
{
public:
    explicit CentralSpikedFeature(Block* block);
    virtual bool place(Level* level, Random& random, const BlockPos& origin);

private:
    Block* mBlock;
};

#endif
