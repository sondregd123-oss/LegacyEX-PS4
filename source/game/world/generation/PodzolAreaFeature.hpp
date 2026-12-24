#ifndef GAME_WORLD_GENERATION_PODZOLAREAFEATURE_HPP
#define GAME_WORLD_GENERATION_PODZOLAREAFEATURE_HPP

#include "game/world/generation/Feature.hpp"

class BlockPos;
class Level;
class Random;

class PodzolAreaFeature : public Feature
{
public:
    PodzolAreaFeature();
    virtual bool place(Level* level, Random& random, const BlockPos& origin);
};

#endif
