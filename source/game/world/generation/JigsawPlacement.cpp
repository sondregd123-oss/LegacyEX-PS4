#include "game/world/generation/JigsawPlacement.hpp"
#include "game/world/generation/Villager.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/core/Mth.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/EntityType.hpp"

#include <boost/unordered_map.hpp>

#include "game/core/BoundingBox.hpp"
#include "game/core/DataInputStream.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/core/Direction.hpp"
#include "game/core/Rotation.hpp"
#include "game/data/LevelStorage.hpp"
#include "game/util/Random.hpp"
#include "game/world/GenericOverworldLevelSource.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/LevelType.hpp"
#include "game/world/biome/Biome.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/FallingBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/chunk/ChunkPrimer.hpp"
#include "game/world/generation/JigsawPools.hpp"
#include "game/world/generation/StructureFeatureIO.hpp"

VillagePiece::VillagePiece()
    : StructurePiece(0),
      mElement(NULL),
      mPosition(),
      mElementRotation(Rotation::NONE),
      mVillageType(eVillageType_Plains)
{
}

VillagePiece::VillagePiece(StructurePoolElement* element, const BlockPos& position, Rotation* rotation,
                           BoundingBox* box, int villageType)
    : StructurePiece(0),
      mElement(element),
      mPosition(position),
      mElementRotation(rotation),
      mVillageType(villageType)
{
    mBoundingBox = box;
}

StructurePiece* VillagePiece::Create()
{
    return new VillagePiece();
}

void VillagePiece::loadStatic()
{
    StructureFeatureIO::setPieceId(eStructurePiece_JigsawVillagePiece, VillagePiece::Create, L"ViJP");
}

EStructurePiece VillagePiece::GetType()
{
    return eStructurePiece_JigsawVillagePiece;
}

void VillagePiece::addAdditionalSaveData(DataOutputStream* output)
{
    output->writeUTF(mElement != NULL ? mElement->getName() : L"");
    output->writeInt(mPosition.x);
    output->writeInt(mPosition.y);
    output->writeInt(mPosition.z);
    output->writeInt(mElementRotation->getType());
    output->writeInt(mVillageType);
}

void VillagePiece::readAdditionalSaveData(DataInputStream* input, StructureManager*)
{
    JigsawPools::bootstrap();
    mElement = JigsawPools::getElement(input->readUTF());
    int x = input->readInt();
    int y = input->readInt();
    int z = input->readInt();
    mPosition = BlockPos(x, y, z);
    mElementRotation = Rotation::byType((Rotation::eTYPE)input->readInt());
    mVillageType = input->readInt();
}

void VillagePiece::spawnEntities(Level* level, Random& random, BoundingBox* box)
{
    std::vector<MarkerSpawn> waiting;
    if (level->getGameRules()->getBoolean(GameRules::RULE_DOMOBSPAWNING))
    {
        for (size_t i = 0; i < mMarkerSpawns.size(); ++i)
        {
            const MarkerSpawn& spawn = mMarkerSpawns[i];
            if (!box->isInside(spawn.mPos))
            {
                waiting.push_back(spawn);
                continue;
            }
            ResourceLocation location(spawn.mName);
            if (!EntityIO::isValidEntityType(location))
                continue;
            boost::shared_ptr<Entity> entity = EntityIO::newEntity(location, level);
            if (entity == NULL)
                continue;
            if (eTYPE_DERIVED_FROM(EntityType::MOB, entity->GetType()))
            {
                boost::shared_ptr<Mob> mob = boost::static_pointer_cast<Mob>(entity);
                mob->setPersistenceRequired(true);
                float yaw = Mth::wrapDegrees(level->mRandom->nextFloat() * 360.0f);
                mob->moveTo(spawn.mPos.x + 0.5, spawn.mPos.y, spawn.mPos.z + 0.5, yaw, 0.0f);
                mob->setDespawnProtected();
                mob->setYHeadRot(mob->mYRot);
                mob->setYBodyRot(mob->mYRot);
                Villager::SpawningData villageData(false, true, mVillageType);
                MobGroupData* data = mob->GetType() == EntityType::VILLAGER ? &villageData : NULL;
                mob->finalizeMobSpawn(level->getCurrentDifficultyAt(BlockPos(mob)), data, L"");
                if (!spawn.mEvent.empty())
                    mob->fireEvent(spawn.mEvent);
            }
            level->addEntity(entity);
        }
    }
    mMarkerSpawns = waiting;
}

void VillagePiece::move(int x, int y, int z)
{
    StructurePiece::move(x, y, z);
    mPosition = mPosition.offset(x, y, z);
}

StructurePoolElement* VillagePiece::getElement() const
{
    return mElement;
}

const BlockPos& VillagePiece::getPosition() const
{
    return mPosition;
}

Rotation* VillagePiece::getElementRotation() const
{
    return mElementRotation;
}

int VillagePiece::getVillageType() const
{
    return mVillageType;
}

void VillagePiece::fillColumnBelow(Level* level, const BlockPos& pos, BoundingBox* box, const BlockState* state,
                                   Random& random)
{
    int bottom = pos.y - random.nextInt(8, 11);
    for (int y = pos.y - 1; y > bottom; --y)
    {
        BlockPos below(pos.x, y, pos.z);
        const BlockState* existing = level->getBlockState(below);
        if (existing->getBlock() != Blocks::air && !existing->getMaterial()->isLiquid())
            return;
        if (!box->isInside(below))
            return;
        level->setBlock(below, state, 2, false);
    }
}

bool VillagePiece::postProcess(Level* level, Random& random, BoundingBox* box)
{
    if (mElement == NULL)
        return true;
    JigsawPools::setStructureManager(level->getLevelStorage()->getStructureManager());

    BoundingBox* bounds = mBoundingBox;
    if (mElement->getProjection() == StructurePoolElement::eProjection_TerrainMatching)
        return mElement->place(level, mPosition, mElementRotation, box, random, mMarkerSpawns);

    BlockPos middle(bounds->x0 + bounds->getXSpan() / 2, bounds->y0 - 2, bounds->z0 + bounds->getZSpan() / 2);
    if (bounds->x0 < bounds->x1 && level->getBlockState(middle)->getBlock() == Blocks::air
        && level->getBlockState(BlockPos(bounds->x0, bounds->y0 - 1, bounds->z0))->getBlock() == Blocks::air
        && level->getBlockState(BlockPos(bounds->x0, bounds->y0 - 1, bounds->z1))->getBlock() == Blocks::air
        && level->getBlockState(BlockPos(bounds->x1, bounds->y0 - 1, bounds->z1))->getBlock() == Blocks::air
        && level->getBlockState(BlockPos(bounds->x1, bounds->y0 - 1, bounds->z0))->getBlock() == Blocks::air)
        return true;

    bool placed = mElement->place(level, mPosition, mElementRotation, box, random, mMarkerSpawns);

    int y = bounds->y0;
    for (int x = bounds->x0; x <= bounds->x1; ++x)
    {
        for (int z = bounds->z0; z <= bounds->z1; ++z)
        {
            BlockPos pos(x, y, z);
            if (level->isEmptyBlock(pos))
                continue;
            if (level->getBlockState(pos)->getMaterial() == Material::LEAVES)
                continue;
            Biome::BlockPair top = level->getBiome(pos)->mTopBlock;
            Block* topBlock = Block::byId(top.blockId);
            const BlockState* state = topBlock != NULL ? topBlock->getBlockState(top.blockData) : NULL;
            if (state == NULL || state == Blocks::grass->defaultBlockState())
                state = Blocks::dirt->defaultBlockState();
            fillColumnBelow(level, pos, box, state, random);
        }
    }

    BlockPos centre = bounds->getCenter();
    for (int x = centre.x - 12; x <= centre.x + 12; ++x)
    {
        for (int z = centre.z - 12; z <= centre.z + 12; ++z)
        {
            BlockPos pos(x, y, z);
            const BlockState* state = level->getBlockState(pos);
            if (dynamic_cast<FallingBlock*>(state->getBlock()) == NULL)
                continue;
            const BlockState* support =
                state == Blocks::sand->defaultBlockState() ? state : Blocks::stone->defaultBlockState();
            for (int belowY = y - 1; belowY > 1; --belowY)
            {
                BlockPos below(x, belowY, z);
                const BlockState* existing = level->getBlockState(below);
                if (dynamic_cast<FallingBlock*>(existing->getBlock()) != NULL)
                    continue;
                if (existing->getBlock() == Blocks::air || existing->getBlock() == Blocks::flowing_water)
                    level->setBlock(below, support, 2, false);
                break;
            }
        }
    }
    return placed;
}

namespace
{
bool isExcludedBiome(Biome* biome)
{
    return biome == Biome::EXTREME_HILLS || biome == Biome::EXTREME_HILLS_PLUS_TREES
           || biome == Biome::EXTREME_HILLS_MUTATED || biome == Biome::EXTREME_HILLS_PLUS_TREES_MUTATED
           || biome == Biome::ICE_MOUNTAINS || biome == Biome::OCEAN || biome == Biome::DEEP_OCEAN
           || biome == Biome::WARM_OCEAN || biome == Biome::DEEP_WARM_OCEAN || biome == Biome::LUKEWARM_OCEAN
           || biome == Biome::DEEP_LUKEWARM_OCEAN || biome == Biome::COLD_OCEAN || biome == Biome::DEEP_COLD_OCEAN
           || biome == Biome::FROZEN_OCEAN || biome == Biome::DEEP_FROZEN_OCEAN;
}

class Placer
{
public:
    Placer(Level* level, GenericOverworldLevelSource* source, Random& random, std::vector<StructurePiece*>& pieces,
           int maxDepth)
        : mLevel(level),
          mSource(source),
          mRandom(random),
          mPieces(pieces),
          mMaxDepth(maxDepth)
    {
    }

    ~Placer()
    {
        for (std::vector<BoundingBox*>::iterator it = mSpareBoxes.begin(); it != mSpareBoxes.end(); ++it)
            delete *it;
    }

    void addPieces(VillagePiece* parent, int depth);
    int getSurfaceHeight(int x, int z);
    int getPrimerHeight(int x, int z);

private:
    bool tryPlace(VillagePiece* parent, const StructurePoolElement::Jigsaw& jigsaw, BoundingBox* parentBox,
                  std::vector<BoundingBox*>& insideBoxes, const BlockPos& target, StructureTemplatePool* pool,
                  int depth);
    bool isValidPos(BoundingBox* box);

    Level* mLevel;
    GenericOverworldLevelSource* mSource;
    Random& mRandom;
    std::vector<StructurePiece*>& mPieces;
    int mMaxDepth;
    boost::unordered_map<long long, arrayWithLength<unsigned short> > mChunkHeights;
    std::vector<BoundingBox*> mSpareBoxes;
};

bool isFlat(Level* level)
{
    return level->getLevelData()->getGeneratorType() == LevelType::FLAT;
}

int Placer::getPrimerHeight(int x, int z)
{
    int chunkX = x >> 4;
    int chunkZ = z >> 4;
    long long key = ((long long)chunkX << 32) | (unsigned int)chunkZ;
    boost::unordered_map<long long, arrayWithLength<unsigned short> >::iterator it = mChunkHeights.find(key);
    if (it == mChunkHeights.end())
    {
        arrayWithLength<unsigned short> elements(0x10000, true);
        ChunkPrimer primer(false, elements);
        mSource->prepareHeights(chunkX, chunkZ, &primer);
        arrayWithLength<unsigned short> heights(256, true);
        for (int localX = 0; localX < 16; ++localX)
        {
            for (int localZ = 0; localZ < 16; ++localZ)
                heights[localX * 16 + localZ] = (unsigned short)primer.getHighestSolidPos(localX, localZ);
        }
        delete[] elements.data;
        it = mChunkHeights.insert(std::make_pair(key, heights)).first;
    }
    return it->second[(x & 15) * 16 + (z & 15)];
}

int Placer::getSurfaceHeight(int x, int z)
{
    int height = getPrimerHeight(x, z);
    int seaLevel = isFlat(mLevel) ? 0 : mLevel->getSeaLevel();
    return height < seaLevel ? seaLevel : height;
}

bool Placer::isValidPos(BoundingBox* box)
{
    if (isExcludedBiome(mLevel->getBiome(BlockPos(box->x0, 64, box->z0))))
        return false;
    if (isExcludedBiome(mLevel->getBiome(BlockPos(box->x1, 64, box->z1))))
        return false;
    if (isExcludedBiome(mLevel->getBiome(BlockPos(box->x0, 64, box->z1))))
        return false;
    if (isExcludedBiome(mLevel->getBiome(BlockPos(box->x1, 64, box->z0))))
        return false;
    return true;
}

void Placer::addPieces(VillagePiece* parent, int depth)
{
    if (depth > mMaxDepth)
        return;

    StructurePoolElement* element = parent->getElement();
    std::vector<StructurePoolElement::Jigsaw> jigsaws =
        element->getJigsaws(parent->getPosition(), parent->getElementRotation());
    JigsawPools::shuffle(jigsaws, mRandom);
    std::vector<BoundingBox*> insideBoxes;

    for (std::vector<StructurePoolElement::Jigsaw>::iterator it = jigsaws.begin(); it != jigsaws.end(); ++it)
    {
        BlockPos target = it->mPos.relative(it->mFacing);
        StructureTemplatePool* pool = JigsawPools::getPool(it->mTargetPool);
        if (pool == NULL || !pool->isUsable())
            continue;
        StructureTemplatePool* fallback = JigsawPools::getPool(pool->getFallback());
        BoundingBox* parentBox = element->getBoundingBox(parent->getPosition(), parent->getElementRotation());
        mSpareBoxes.push_back(parentBox);

        bool placed = false;
        if (depth != mMaxDepth)
            placed = tryPlace(parent, *it, parentBox, insideBoxes, target, pool, depth);
        if (!placed && fallback != NULL && fallback->isUsable())
            tryPlace(parent, *it, parentBox, insideBoxes, target, fallback, depth);
    }
}

bool Placer::tryPlace(VillagePiece* parent, const StructurePoolElement::Jigsaw& jigsaw, BoundingBox* parentBox,
                      std::vector<BoundingBox*>& insideBoxes, const BlockPos& target, StructureTemplatePool* pool,
                      int depth)
{
    bool inside = parentBox->isInside(target);
    int surface = getSurfaceHeight(jigsaw.mPos.x, jigsaw.mPos.z);
    std::vector<StructurePoolElement*> templates = pool->getShuffledTemplates(mRandom);

    for (std::vector<StructurePoolElement*>::iterator element = templates.begin(); element != templates.end();
         ++element)
    {
        if (*element == NULL || !(*element)->canPlace())
            return true;

        std::vector<Rotation*> rotations;
        rotations.push_back(Rotation::CLOCKWISE_90);
        rotations.push_back(Rotation::CLOCKWISE_180);
        rotations.push_back(Rotation::COUNTERCLOCKWISE_90);
        rotations.push_back(Rotation::NONE);
        JigsawPools::shuffle(rotations, mRandom);

        for (std::vector<Rotation*>::iterator rotation = rotations.begin(); rotation != rotations.end(); ++rotation)
        {
            std::vector<StructurePoolElement::Jigsaw> childJigsaws = (*element)->getJigsaws(BlockPos::ZERO, *rotation);
            JigsawPools::shuffle(childJigsaws, mRandom);

            for (std::vector<StructurePoolElement::Jigsaw>::iterator child = childJigsaws.begin();
                 child != childJigsaws.end(); ++child)
            {
                if (child->mFacing != jigsaw.mFacing->getOpposite()
                    || child->mAttachementType != jigsaw.mAttachementType)
                    continue;

                BlockPos offset(target.x - child->mPos.x, target.y - child->mPos.y, target.z - child->mPos.z);
                int dy = (jigsaw.mPos.y - parentBox->y0) - child->mPos.y + jigsaw.mFacing->getStepY();
                int newY = surface - 1 + dy;
                if (parent->getElement()->getProjection() == StructurePoolElement::eProjection_Rigid
                    && (*element)->getProjection() == StructurePoolElement::eProjection_Rigid)
                    newY = parentBox->y0 + dy;

                BoundingBox* box = (*element)->getBoundingBox(offset, *rotation);
                int shift = newY - box->y0;
                box->move(0, shift, 0);
                offset = offset.offset(0, shift, 0);

                bool blocked = false;
                if (!inside)
                {
                    for (std::vector<StructurePiece*>::iterator piece = mPieces.begin(); piece != mPieces.end();
                         ++piece)
                    {
                        BoundingBox* other = (*piece)->getBoundingBox();
                        if (box->intersects(other->x0, other->z0, other->x1, other->z1))
                        {
                            blocked = true;
                            break;
                        }
                    }
                }
                else
                {
                    blocked = box->x0 < parentBox->x0 || box->x1 > parentBox->x1 || box->z0 < parentBox->z0
                              || box->z1 > parentBox->z1;
                    for (std::vector<BoundingBox*>::iterator other = insideBoxes.begin();
                         !blocked && other != insideBoxes.end(); ++other)
                        blocked = box->intersects((*other)->x0, (*other)->z0, (*other)->x1, (*other)->z1);
                    if (!blocked)
                    {
                        BoundingBox* kept = new BoundingBox(box);
                        insideBoxes.push_back(kept);
                        mSpareBoxes.push_back(kept);
                    }
                }

                if (blocked || !isValidPos(box))
                {
                    delete box;
                    continue;
                }

                int villageType = static_cast<VillagePiece*>(mPieces.front())->getVillageType();
                VillagePiece* piece = new VillagePiece(*element, offset, *rotation, box, villageType);
                mPieces.push_back(piece);
                addPieces(piece, depth + 1);
                return true;
            }
        }
    }
    return false;
}
}

void JigsawPlacement::addVillagePieces(Level* level, GenericOverworldLevelSource* source, Random& random, int chunkX,
                                       int chunkZ, int maxDepth, std::vector<StructurePiece*>& pieces)
{
    JigsawPools::bootstrap();
    JigsawPools::setStructureManager(level->getLevelStorage()->getStructureManager());

    BlockPos origin(chunkX * 16 + 8, 0, chunkZ * 16 + 8);
    int villageType = JigsawPools::getVillageType(level->getBiome(origin));
    Rotation* rotation = Rotation::VALUES[random.nextInt(4)];

    const wchar_t* poolName = L"minecraft:village/plains/town_centers";
    if (villageType == eVillageType_Desert)
        poolName = L"minecraft:village/desert/town_centers";
    else if (villageType == eVillageType_Snowy)
        poolName = L"minecraft:village/snowy/town_centers";
    else if (villageType == eVillageType_Savanna)
        poolName = L"minecraft:village/savanna/town_centers";
    else if (villageType == eVillageType_Taiga)
        poolName = L"minecraft:village/taiga/town_centers";
    StructureTemplatePool* pool = JigsawPools::getPool(poolName);
    if (pool == NULL)
        return;
    StructurePoolElement* element = pool->getRandomTemplate(random);
    if (element == NULL)
        return;

    Placer placer(level, source, random, pieces, maxDepth);

    BoundingBox* box = element->getBoundingBox(origin, rotation);
    BlockPos centre = box->getCenter();
    int centreChunkX = centre.x >> 4;
    int centreChunkZ = centre.z >> 4;
    int localX = centre.x - centreChunkX * 16;
    int localZ = centre.z - centreChunkZ * 16;
    int minX = localX - 1 < 0 ? 0 : localX - 1;
    int maxX = localX + 1 > 14 ? 14 : localX + 1;
    int minZ = localZ - 1 < 0 ? 0 : localZ - 1;
    int maxZ = localZ + 1 > 14 ? 14 : localZ + 1;
    int count = 0;
    int total = 0;
    for (int x = minX; x <= maxX; ++x)
    {
        for (int z = minZ; z <= maxZ; ++z)
        {
            int height = placer.getPrimerHeight(centreChunkX * 16 + x, centreChunkZ * 16 + z);
            if (height > 0)
            {
                ++count;
                total += height;
            }
        }
    }
    int seaLevel = isFlat(level) ? 0 : level->getSeaLevel();
    int average = count > 0 ? total / count : 0;
    if (average < seaLevel)
        average = seaLevel;
    int shift = average - 1 - box->y0;
    box->move(0, shift, 0);
    BlockPos position = origin.offset(0, shift, 0);

    VillagePiece* start = new VillagePiece(element, position, rotation, box, villageType);
    pieces.push_back(start);
    placer.addPieces(start, 0);
}
