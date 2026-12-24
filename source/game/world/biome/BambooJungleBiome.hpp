#ifndef GAME_WORLD_BIOME_BAMBOOJUNGLEBIOME_HPP
#define GAME_WORLD_BIOME_BAMBOOJUNGLEBIOME_HPP

#include "game/world/biome/Biome.hpp"

class BambooJungleBiome : public Biome
{
public:
    BambooJungleBiome(EBiomeIDs biomeId, BiomeProperties* properties);

    virtual AbstractTreeFeature* getTreeFeature(Random& random);
    virtual Feature* getGrassFeature(Random& random);
    virtual void decorate(Level* level, Random& random, const BlockPos& pos);
    virtual EBiomeBaseClass getBaseClass();
};

#endif
