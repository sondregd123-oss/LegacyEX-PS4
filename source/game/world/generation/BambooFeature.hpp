#ifndef GAME_WORLD_GENERATION_BAMBOOFEATURE_HPP
#define GAME_WORLD_GENERATION_BAMBOOFEATURE_HPP

#include "game/world/generation/Feature.hpp"

class BlockPos;
class Level;
class Random;

class BambooFeature : public Feature
{
public:
    BambooFeature();
    virtual bool place(Level* level, Random& random, const BlockPos& origin);
};

#endif
