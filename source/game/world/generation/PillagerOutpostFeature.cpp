#include "game/world/generation/PillagerOutpostFeature.hpp"

#include <algorithm>

#include "game/core/BoundingBox.hpp"
#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/CMinecraftApp.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/Rotation.hpp"
#include "game/data/LevelStorage.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/biome/FjFeatureBiomeRequirements.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/chunk/ChunkPos.hpp"
#include "game/world/generation/FlatGeneratorInfo.hpp"
#include "game/world/generation/PillagerOutpostPieces.hpp"
#include "game/world/generation/StructurePiece.hpp"

static const int OUTPOST_SALT = 165745296;

static std::vector<Biome*>* gOutpostSpawnBiomes = NULL;
static FjFeatureBiomeRequirements* gOutpostBiomeRequirements = NULL;
static std::vector<Biome::MobSpawnerData*>* gOutpostEnemies = NULL;

std::vector<Biome*>* PillagerOutpostFeature::GetSpawnBiomes()
{
    if (gOutpostSpawnBiomes == NULL)
    {
        gOutpostSpawnBiomes = new std::vector<Biome*>;
        gOutpostSpawnBiomes->reserve(9);
        gOutpostSpawnBiomes->push_back(Biome::DESERT);
        gOutpostSpawnBiomes->push_back(Biome::ICE_PLAINS);
        gOutpostSpawnBiomes->push_back(Biome::PLAINS);
        gOutpostSpawnBiomes->push_back(Biome::SUNFLOWER_PLAINS);
        gOutpostSpawnBiomes->push_back(Biome::SAVANNA);
        gOutpostSpawnBiomes->push_back(Biome::TAIGA);
        gOutpostSpawnBiomes->push_back(Biome::TAIGA_HILLS);
        gOutpostSpawnBiomes->push_back(Biome::COLD_TAIGA);
        gOutpostSpawnBiomes->push_back(Biome::COLD_TAIGA_HILLS);
    }
    return gOutpostSpawnBiomes;
}

FjFeatureBiomeRequirements* PillagerOutpostFeature::GetFJBiomeRequirements()
{
    if (gOutpostBiomeRequirements == NULL)
        gOutpostBiomeRequirements = new FjFeatureBiomeRequirements(GetSpawnBiomes(), 4, GetSpawnBiomes(), 32);
    return gOutpostBiomeRequirements;
}

std::vector<Biome::MobSpawnerData*>* PillagerOutpostFeature::GetEnemies()
{
    if (gOutpostEnemies == NULL)
    {
        gOutpostEnemies = new std::vector<Biome::MobSpawnerData*>;
        gOutpostEnemies->push_back(new SpawnerData(9, EntityType::PILLAGER, 7, 7, L""));
        gOutpostEnemies->push_back(
            new SpawnerData(1, EntityType::PILLAGER, 1, 1, L"minecraft:spawn_as_illager_captain"));
    }
    return gOutpostEnemies;
}

bool PillagerOutpostFeature::IsCaptainSpawn(const Biome::MobSpawnerData* spawnerData)
{
    const SpawnerData* data = dynamic_cast<const SpawnerData*>(spawnerData);
    return data != NULL && data->mEvent == L"minecraft:spawn_as_illager_captain";
}

PillagerOutpostFeature::PillagerOutpostFeature(GenericOverworldLevelSource* source)
    : StructureFeature(),
      mSource(source)
{
    mFeatureChunk = FjIsFeatureChunk(GetFJBiomeRequirements(), 40, 50, 6);
    mReducedFeatureChunk = FjIsFeatureChunk::CreateReduced(mFeatureChunk);
}

PillagerOutpostFeature::PillagerOutpostFeature(GenericOverworldLevelSource* source, SuperflatConfig* config)
    : StructureFeature(),
      mSource(source)
{
    FlatGeneratorInfo generatorInfo(config);
    int separation = std::max(6, generatorInfo.getPillagerOutpostSpacing());
    int spacing = std::max(separation + 1, generatorInfo.getPillagerOutpostSpacing());
    mFeatureChunk = FjIsFeatureChunk(GetFJBiomeRequirements(), 40, spacing, separation);
    mReducedFeatureChunk = FjIsFeatureChunk::CreateReduced(mFeatureChunk);
}

std::wstring PillagerOutpostFeature::getFeatureName()
{
    return L"Pillager Outpost";
}

BlockPos* PillagerOutpostFeature::getNearestGeneratedFeature(Level* sourceLevel, const BlockPos& pos,
                                                            bool skipExistingChunks)
{
    level = sourceLevel;
    return StructureFeature::findNearestFeaturePositionBySpacing(sourceLevel, this, pos, 50, 6, OUTPOST_SALT, false,
                                                                 100, skipExistingChunks);
}

bool PillagerOutpostFeature::postProcess(Level* level, Random& random, ChunkPos* chunkPos)
{
    restoreSavedData(level);
    for (boost::unordered_map<long long, StructureStart*>::iterator it = mStructureMap.begin();
         it != mStructureMap.end(); ++it)
    {
        std::vector<StructurePiece*>* pieces = it->second->getPieces();
        for (std::vector<StructurePiece*>::iterator piece = pieces->begin(); piece != pieces->end(); ++piece)
            static_cast<PillagerOutpostPiece*>(*piece)->setLevelSource(mSource);
    }
    return StructureFeature::postProcess(level, random, chunkPos);
}

bool PillagerOutpostFeature::isFeatureChunk(int chunkX, int chunkZ, bool flatWorld)
{
    int sizeInChunks = level->getLevelData()->getXZSize();
    FjIsFeatureChunk* featureChunk = FjIsFeatureChunk::UseReducedSpacing(sizeInChunks, flatWorld)
                                         ? &mReducedFeatureChunk
                                         : &mFeatureChunk;
    ChunkPos centerChunk = featureChunk->getCenterChunk(chunkX, chunkZ);
    bool result = featureChunk->isFeatureChunk(*level->getRandomFor(centerChunk.x, centerChunk.z, OUTPOST_SALT),
                                               level->getBiomeSource(), sizeInChunks, chunkX, chunkZ);
    result = canPlaceFeatureInChunk(result, eFeatureType_PillagerOutpost, chunkX, chunkZ);
    if (result)
        gApp.AddTerrainFeaturePosition((_eTerrainFeatureType)13, chunkX, chunkZ);
    return result;
}

StructureStart* PillagerOutpostFeature::createStructureStart(int chunkX, int chunkZ)
{
    PillagerOutpostStart* start = new PillagerOutpostStart(chunkX, chunkZ);
    Rotation* rotation = Rotation::VALUES[random.nextInt(4)];
    StructureManager* structureManager = level->getLevelStorage()->getStructureManager();
    PillagerOutpostPieces::addPieces(structureManager, BlockPos(chunkX * 16, 90, chunkZ * 16), rotation,
                                     *start->getPieces(), random, level->mDimension, mSource);
    start->calculateBoundingBox();
    return start;
}

PillagerOutpostFeature::PillagerOutpostStart::PillagerOutpostStart() : StructureStart(0, 0)
{
}

PillagerOutpostFeature::PillagerOutpostStart::PillagerOutpostStart(int chunkX, int chunkZ)
    : StructureStart(chunkX, chunkZ)
{
}

void PillagerOutpostFeature::PillagerOutpostStart::postProcess(Level* level, Random& random, BoundingBox* box)
{
    StructureStart::postProcess(level, random, box);
    for (std::vector<StructurePiece*>::iterator it = mPieces.begin(); it != mPieces.end(); ++it)
    {
        BoundingBox bounds((*it)->getBoundingBox());
        for (int x = bounds.x0; x <= bounds.x1; ++x)
        {
            for (int z = bounds.z0; z <= bounds.z1; ++z)
            {
                BlockPos pos(x, bounds.y0, z);
                if (level->isEmptyBlock(pos))
                    continue;
                Block* block = level->getBlockState(pos)->getBlock();
                if (block == Blocks::leaves || block == Blocks::leaves2)
                    continue;
                const BlockState* state = block->mFullBlock ? block->defaultBlockState()
                                                            : Blocks::cobblestone->defaultBlockState();
                fillBelow(level, pos, box, state);
            }
        }
    }
}

void PillagerOutpostFeature::PillagerOutpostStart::fillBelow(Level* level, const BlockPos& pos, BoundingBox* box,
                                                            const BlockState* state)
{
    for (int y = pos.y - 1; y >= 2; --y)
    {
        BlockPos below(pos.x, y, pos.z);
        if (!level->isEmptyBlock(below))
        {
            const BlockState* belowState = level->getBlockState(below);
            if (belowState->getBlock() != Blocks::snow_layer && !belowState->getMaterial()->isLiquid())
                return;
        }
        if (!box->isInside(below))
            return;
        level->setBlock(below, state, Block::UPDATE_CLIENTS, false);
    }
}

EStructureStart PillagerOutpostFeature::PillagerOutpostStart::GetType()
{
    return eStructureStart_PillagerOutpost;
}

StructureStart* PillagerOutpostFeature::PillagerOutpostStart::Create()
{
    return new PillagerOutpostStart();
}
