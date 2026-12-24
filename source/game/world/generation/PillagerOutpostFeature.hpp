#ifndef GAME_WORLD_GENERATION_PILLAGEROUTPOSTFEATURE_HPP
#define GAME_WORLD_GENERATION_PILLAGEROUTPOSTFEATURE_HPP

#include <string>
#include <vector>

#include "game/world/biome/Biome.hpp"
#include "game/world/chunk/FjIsFeatureChunk.hpp"
#include "game/world/generation/StructureFeature.hpp"
#include "game/world/generation/StructureStart.hpp"

class BiomeSource;
class BlockPos;
class BoundingBox;
class ChunkPos;
class FjFeatureBiomeRequirements;
class GenericOverworldLevelSource;
class Level;
class Random;
class SuperflatConfig;

class PillagerOutpostFeature : public StructureFeature
{
public:
    class SpawnerData : public Biome::MobSpawnerData
    {
    public:
        SpawnerData(int weight, unsigned long long entityBaseClass, int minCount, int maxCount,
                    const std::wstring& event)
            : Biome::MobSpawnerData(weight, entityBaseClass, minCount, maxCount),
              mEvent(event)
        {
        }

        std::wstring mEvent;
    };

    class PillagerOutpostStart : public StructureStart
    {
    public:
        PillagerOutpostStart();
        PillagerOutpostStart(int chunkX, int chunkZ);

        virtual void postProcess(Level* level, Random& random, BoundingBox* box);
        virtual EStructureStart GetType();
        static StructureStart* Create();

    private:
        void fillBelow(Level* level, const BlockPos& pos, BoundingBox* box, const BlockState* state);
    };

    explicit PillagerOutpostFeature(GenericOverworldLevelSource* source);
    PillagerOutpostFeature(GenericOverworldLevelSource* source, SuperflatConfig* config);

    static std::vector<Biome*>* GetSpawnBiomes();
    static FjFeatureBiomeRequirements* GetFJBiomeRequirements();
    static std::vector<Biome::MobSpawnerData*>* GetEnemies();
    static bool IsCaptainSpawn(const Biome::MobSpawnerData* spawnerData);

    virtual std::wstring getFeatureName();
    virtual BlockPos* getNearestGeneratedFeature(Level* level, const BlockPos& pos, bool skipExistingChunks);
    virtual bool postProcess(Level* level, Random& random, ChunkPos* chunkPos);
    virtual bool isFeatureChunk(int chunkX, int chunkZ, bool flatWorld);
    virtual StructureStart* createStructureStart(int chunkX, int chunkZ);

private:
    GenericOverworldLevelSource* mSource;
    FjIsFeatureChunk mFeatureChunk;
    FjIsFeatureChunk mReducedFeatureChunk;
};

#endif
