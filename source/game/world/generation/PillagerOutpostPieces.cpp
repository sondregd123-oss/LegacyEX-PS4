#include "game/world/generation/PillagerOutpostPieces.hpp"

#include <algorithm>

#include <boost/shared_ptr.hpp>

#include "game/core/BoundingBox.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/core/DataInputStream.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/Pillager.hpp"
#include "game/core/Rotation.hpp"
#include "game/util/Random.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/GenericOverworldLevelSource.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/LevelType.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockEntity.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/ChestBlockEntity.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/chunk/ChunkPos.hpp"
#include "game/world/chunk/ChunkPrimer.hpp"
#include "game/world/chunk/LevelChunk.hpp"
#include "game/world/generation/StructureFeatureIO.hpp"
#include "game/world/generation/StructureManager.hpp"
#include "game/world/generation/StructurePlaceSettings.hpp"
#include "game/world/generation/StructureTemplate.hpp"
#include "game/world/generation/VillagerGolem.hpp"

static const eMinecraftStructureTemplate FEATURE_TEMPLATES[6] = {
    eMinecraftStructureTemplate_PillageroutpostFeatureCage1,  eMinecraftStructureTemplate_PillageroutpostFeatureCage2,
    eMinecraftStructureTemplate_PillageroutpostFeatureLogs,   eMinecraftStructureTemplate_PillageroutpostFeatureTargets,
    eMinecraftStructureTemplate_PillageroutpostFeatureTent1, eMinecraftStructureTemplate_PillageroutpostFeatureTent2};

PillagerOutpostPiece::PillagerOutpostPiece()
    : TemplateStructurePiece(0),
      mTemplateType(eMinecraftStructureTemplate_PillageroutpostWatchtower),
      mRotation(Rotation::NONE),
      mIntegrity(1.0f),
      mIsFeature(false),
      mHeightSet(false),
      mLevelSource(NULL)
{
}

PillagerOutpostPiece::PillagerOutpostPiece(StructureManager* structureManager, int templateType,
                                           const BlockPos& position, Rotation* rotation, float integrity,
                                           bool isFeature, Dimension* dimension,
                                           GenericOverworldLevelSource* levelSource)
    : TemplateStructurePiece(0),
      mTemplateType(templateType),
      mRotation(rotation),
      mIntegrity(integrity),
      mIsFeature(isFeature),
      mHeightSet(false),
      mLevelSource(levelSource)
{
    mTemplatePosition = position;
    setupTemplate(structureManager);
    getBoundingBox()->y0 = dimension->getSeaLevel();
    getBoundingBox()->y1 = static_cast<int>(dimension->getCloudHeight());
}

void PillagerOutpostPiece::setupTemplate(StructureManager* structureManager)
{
    const StructureTemplate* structureTemplate =
        structureManager->getOrCreate(static_cast<eMinecraftStructureTemplate>(mTemplateType));
    StructurePlaceSettings* settings = new StructurePlaceSettings();
    settings->setIgnoreEntities(false);
    settings->setRotation(mRotation);
    settings->setIgnoreBlock(NULL);
    settings->setSkipNeighbourUpdates(true);
    setup(structureTemplate, mTemplatePosition, settings);
}

StructurePiece* PillagerOutpostPiece::Create()
{
    return new PillagerOutpostPiece();
}

void PillagerOutpostPiece::loadStatic()
{
    StructureFeatureIO::setPieceId(eStructurePiece_PillagerOutpostPiece, Create, L"PCP");
}

EStructurePiece PillagerOutpostPiece::GetType()
{
    return eStructurePiece_PillagerOutpostPiece;
}

void PillagerOutpostPiece::addAdditionalSaveData(DataOutputStream* output)
{
    TemplateStructurePiece::addAdditionalSaveData(output);
    output->writeInt(mTemplateType);
    output->writeFloat(mIntegrity);
    output->writeInt(mRotation->getType());
    output->writeBoolean(mIsFeature);
    output->writeBoolean(mHeightSet);
}

void PillagerOutpostPiece::readAdditionalSaveData(DataInputStream* input, StructureManager* structureManager)
{
    TemplateStructurePiece::readAdditionalSaveData(input, structureManager);
    mTemplateType = input->readInt();
    mIntegrity = input->readFloat();
    mRotation = Rotation::byType(static_cast<Rotation::eTYPE>(input->readInt() & 3));
    mIsFeature = input->readBoolean();
    mHeightSet = input->readBoolean();
    BoundingBox savedBox(getBoundingBox());
    setupTemplate(structureManager);
    *getBoundingBox() = savedBox;
}

void PillagerOutpostPiece::setLevelSource(GenericOverworldLevelSource* levelSource)
{
    if (mLevelSource == NULL)
        mLevelSource = levelSource;
}

bool PillagerOutpostPiece::postProcess(Level* level, Random& random, BoundingBox* box)
{
    if (!mHeightSet && !findHeight(level))
        return false;
    mPlaceSettings->setIntegrity(mIntegrity);
    return TemplateStructurePiece::postProcess(level, random, box);
}

static bool IsLiquidBelow(Level* level, const BlockPos& pos)
{
    return level->getBlockState(pos.below())->getMaterial()->isLiquid();
}

bool PillagerOutpostPiece::findHeight(Level* level)
{
    if (mLevelSource == NULL)
        return false;
    BoundingBox* bounds = getBoundingBox();
    BlockPos middle = bounds->getCenter();
    BlockPos centre(middle.x, bounds->y0, middle.z);
    int halfX = bounds->getXSpan() / 2;
    int halfZ = bounds->getZSpan() / 2;
    BlockPos points[5] = {centre, centre.offset(halfX, 0, 0), centre.offset(0, 0, halfZ),
                          centre.offset(-halfX, 0, 0), centre.offset(0, 0, -halfZ)};

    arrayWithLength<unsigned short> elements(0x10000, true);
    ChunkPrimer primer(true, elements);
    int heights[5];
    ChunkPos primed(points[0]);
    mLevelSource->prepareHeights(primed.x, primed.z, &primer);
    for (int i = 0; i < 5; ++i)
    {
        ChunkPos chunk(points[i]);
        if (chunk.x != primed.x || chunk.z != primed.z)
        {
            mLevelSource->prepareHeights(chunk.x, chunk.z, &primer);
            primed = chunk;
        }
        heights[i] = primer.getHighestSolidPos(points[i].x - chunk.x * 16, points[i].z - chunk.z * 16);
    }

    int lowest = *std::min_element(heights, heights + 5);
    int highest = *std::max_element(heights, heights + 5);
    int floor = level->getLevelData()->getGeneratorType() != LevelType::FLAT ? level->mDimension->getSeaLevel() : 0;
    lowest = std::max(lowest, floor);

    int height;
    if (mIsFeature)
    {
        if (IsLiquidBelow(level, points[0]))
            return false;
        bool liquid = false;
        for (int i = 1; i < 5 && !liquid; ++i)
            liquid = IsLiquidBelow(level, points[i]);
        if (highest - lowest > 8 || liquid)
            return false;
        height = heights[0];
    }
    else if (highest - lowest < 9)
    {
        height = (lowest + highest) / 2;
    }
    else
    {
        height = highest - 4;
    }

    mTemplatePosition = BlockPos(mTemplatePosition.x, height, mTemplatePosition.z);
    bounds->move(0, height - bounds->y0, 0);
    bounds->y1 = bounds->y0 + mTemplate->getSize().y;
    mHeightSet = true;
    return true;
}

void PillagerOutpostPiece::handleDataMarker(const std::wstring& marker, const BlockPos& position, Level* level,
                                            Random& random, BoundingBox* box)
{
    if (!box->isInside(position))
        return;
    if (marker == L"cage")
    {
        level->setBlock(position, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
        BlockPos golem = position;
        if (mRotation == Rotation::CLOCKWISE_90)
            golem = golem.offset(1, 0, 0);
        mGolemPositions.push_back(golem);
    }
    else if (marker == L"pillager")
    {
        level->setBlock(position, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
        mPillagerPositions.push_back(position);
    }
    else if (marker == L"captain")
    {
        level->setBlock(position, Blocks::air->defaultBlockState(), Block::UPDATE_ALL, false);
        mCaptainPositions.push_back(position);
    }
    else if (marker == L"topChest")
    {
        BlockPos below = position.below();
        if (!box->isInside(below))
            return;
        boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(below);
        if (blockEntity != NULL && eTYPE_DERIVED_FROM(BlockEntityType::CHEST, blockEntity->GetType()))
        {
            boost::shared_ptr<ChestBlockEntity> chest = boost::static_pointer_cast<ChestBlockEntity>(blockEntity);
            chest->setLootTable(&BuiltInLootTables::PILLAGER_OUTPOST, random.nextLong());
        }
    }
}

void PillagerOutpostPiece::spawnEntities(Level* level, Random& random, BoundingBox* box)
{
    spawnMobs(EntityType::PILLAGER, level, mPillagerPositions, false);
    spawnMobs(EntityType::VILLAGER_GOLEM, level, mGolemPositions, false);
    spawnMobs(EntityType::PILLAGER, level, mCaptainPositions, true);
}

void PillagerOutpostPiece::spawnMobs(unsigned long long type, Level* level, const std::vector<BlockPos>& positions,
                                     bool captain)
{
    if (!level->getGameRules()->getBoolean(GameRules::RULE_DOMOBSPAWNING))
        return;
    setDirty();
    for (size_t i = 0; i < positions.size(); ++i)
    {
        boost::shared_ptr<Mob> mob;
        if (type == EntityType::VILLAGER_GOLEM)
            mob = boost::shared_ptr<Mob>(new VillagerGolem(level));
        else if (type == EntityType::PILLAGER)
            mob = boost::shared_ptr<Mob>(new Pillager(level));
        else
            continue;
        const BlockPos& pos = positions[i];
        mob->setPersistenceRequired(true);
        mob->moveTo(pos.x + 0.5, pos.y, pos.z + 0.5, 0.0f, 0.0f);
        if (captain)
            mob->setSharedFlag(Entity::FLAG_CAPTAIN, true);
        mob->finalizeMobSpawn(level->getCurrentDifficultyAt(pos), NULL, L"");
        level->addEntity(mob);
    }
}

void PillagerOutpostPiece::addSpawnAreas(LevelChunk* chunk)
{
    BoundingBox* bounds = getBoundingBox();
    BoundingBox area(bounds->x0 - 8, bounds->y0, bounds->z0 - 8, bounds->x1 + 8, bounds->y1, bounds->z1 + 8);
    chunk->addSpawnAreaInChunk(&area, LevelChunk::SPAWN_AREA_PILLAGER_OUTPOST);
}

namespace PillagerOutpostPieces
{
static std::vector<BlockPos> FeaturePlaces(Random& random)
{
    const BlockPos corners[4] = {BlockPos(16, 90, 16), BlockPos(-16, 90, 16), BlockPos(16, 90, -16),
                                 BlockPos(-16, 90, -16)};
    std::vector<BlockPos> places;
    for (int i = 0; i < 4; ++i)
    {
        int x = random.nextInt(0, 8);
        int z = random.nextInt(0, 8);
        places.push_back(corners[i].offset(x - 4, 0, z - 4));
    }
    return places;
}

static void AddFeatures(StructureManager* structureManager, Random& random, std::vector<StructurePiece*>& pieces,
                        Dimension* dimension, GenericOverworldLevelSource* levelSource)
{
    BoundingBox* tower = pieces[0]->getBoundingBox();
    BlockPos base(std::min(tower->x0, tower->x1) + 8, 0, std::min(tower->z0, tower->z1) + 8);
    std::vector<BlockPos> places = FeaturePlaces(random);
    for (size_t i = 0; i < places.size(); ++i)
    {
        if (random.nextFloat() >= 0.9f)
            continue;
        Rotation* rotation = Rotation::VALUES[random.nextInt(4)];
        BlockPos pos(places[i].x + base.x, base.y, places[i].z + base.z);
        eMinecraftStructureTemplate type = FEATURE_TEMPLATES[random.nextInt(6)];
        pieces.push_back(
            new PillagerOutpostPiece(structureManager, type, pos, rotation, 1.0f, true, dimension, levelSource));
    }
}

void addPieces(StructureManager* structureManager, const BlockPos& position, Rotation* rotation,
               std::vector<StructurePiece*>& pieces, Random& random, Dimension* dimension,
               GenericOverworldLevelSource* levelSource)
{
    pieces.push_back(new PillagerOutpostPiece(structureManager, eMinecraftStructureTemplate_PillageroutpostWatchtower,
                                              position, rotation, 1.0f, false, dimension, levelSource));
    pieces.push_back(new PillagerOutpostPiece(structureManager,
                                              eMinecraftStructureTemplate_PillageroutpostWatchtowerOvergrown,
                                              position, rotation, 0.05f, false, dimension, levelSource));
    AddFeatures(structureManager, random, pieces, dimension, levelSource);
}
}
