#ifndef GAME_WORLD_GENERATION_BLOCKPILEFEATURE_HPP
#define GAME_WORLD_GENERATION_BLOCKPILEFEATURE_HPP

#include "game/world/generation/Feature.hpp"

class Block;
class BlockPos;
class BlockState;
class Level;
class Random;

class BlockPileFeature : public Feature
{
public:
    explicit BlockPileFeature(Block* block);
    virtual bool place(Level* level, Random& random, const BlockPos& origin);

private:
    void tryPlaceBlock(Level* level, const BlockPos& pos, Random& random);
    const BlockState* getBlockState(Random& random);

    Block* mBlock;
};

#endif
