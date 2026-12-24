#include "game/world/generation/StructureTemplate.hpp"
#include "game/world/block/BlockId.hpp"
#include "game/core/EntityType.hpp"

#include <algorithm>
#include <climits>

#include <boost/shared_ptr.hpp>
#include <boost/unordered_map.hpp>

#include "game/core/BoundingBox.hpp"
#include "game/core/AnonymousDataWalker.hpp"
#include "game/core/DataWalker.hpp"
#include "game/core/Mirror.hpp"
#include "game/core/Rotation.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/DataFixerUpper.hpp"
#include "game/data/DoubleTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/item/Container.hpp"
#include "game/util/Vec3.hpp"
#include "game/util/NbtUtils.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelType.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockEntity.hpp"
#include "game/world/block/BlockRotProcessor.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/chunk/LevelChunk.hpp"
#include "game/world/generation/StructurePlaceSettings.hpp"
#include "game/world/generation/StructureProcessor.hpp"
#include "game/world/generation/JigsawPools.hpp"

static const std::wstring PALETTE_TAG = L"palette";
static const std::wstring ENTITIES_TAG = L"entities";
static const std::wstring BLOCKS_TAG = L"blocks";
static const std::wstring BLOCK_POS_TAG = L"pos";
static const std::wstring BLOCK_STATE_TAG = L"state";
static const std::wstring BLOCK_NBT_TAG = L"nbt";
static const std::wstring ENTITY_POS_TAG = L"pos";
static const std::wstring ENTITY_BLOCK_POS_TAG = L"blockPos";
static const std::wstring ENTITY_NBT_TAG = L"nbt";
static const std::wstring SIZE_TAG = L"size";

static const BlockState* ReadJigsawFinalState(const std::wstring& text)
{
    std::wstring name = text;
    std::wstring properties;
    const size_t open = text.find(L'[');
    if (open != std::wstring::npos)
    {
        name = text.substr(0, open);
        const size_t close = text.find(L']', open);
        properties = text.substr(open + 1, close == std::wstring::npos ? std::wstring::npos : close - open - 1);
    }
    while (!name.empty() && name[name.size() - 1] == L' ')
        name.erase(name.size() - 1);
    if (name.empty())
        return Blocks::air->defaultBlockState();

    CompoundTag description;
    description.putString(L"Name", name);
    if (!properties.empty())
    {
        CompoundTag* propertyTag = new CompoundTag();
        size_t start = 0;
        while (start <= properties.size())
        {
            size_t end = properties.find(L',', start);
            if (end == std::wstring::npos)
                end = properties.size();
            const std::wstring pair = properties.substr(start, end - start);
            const size_t equals = pair.find(L'=');
            if (equals != std::wstring::npos)
                propertyTag->putString(pair.substr(0, equals), pair.substr(equals + 1));
            start = end + 1;
        }
        description.put(L"Properties", propertyTag);
    }
    return NbtUtils::readBlockState(&description);
}
static const std::wstring AUTHOR_TAG = L"author";

StructureTemplate::StructureBlockInfo::~StructureBlockInfo()
{
    delete mNbt;
}

StructureTemplate::StructureEntityInfo::~StructureEntityInfo()
{
    delete mPos;
    delete mNbt;
}

StructureTemplate::StructureTemplate()
{
    mSize = BlockPos::ZERO;
    mAuthor = L"?";
}

StructureTemplate::~StructureTemplate()
{
    for (std::vector<StructureBlockInfo*>::iterator block = mBlocks.begin(); block != mBlocks.end(); ++block)
    {
        delete *block;
    }

    for (std::vector<StructureEntityInfo*>::iterator entity = mEntities.begin(); entity != mEntities.end(); ++entity)
    {
        delete *entity;
    }
}

BlockPos StructureTemplate::getSize() const
{
    return mSize;
}

BlockPos StructureTemplate::transform(const BlockPos& pos, Mirror* mirror, Rotation* rotation)
{
    int x = pos.x;
    int y = pos.y;
    int z = pos.z;

    bool mirrored = true;

    switch (mirror->getType())
    {
    case Mirror::eTYPE_LeftRight:
        z = -z;
        break;

    case Mirror::eTYPE_FrontBack:
        x = -x;
        break;

    default:
        mirrored = false;
        break;
    }

    switch (rotation->getType())
    {
    case Rotation::eTYPE_Clockwise90:
        return BlockPos(-z, y, x);

    case Rotation::eTYPE_Clockwise180:
        return BlockPos(-x, y, -z);

    case Rotation::eTYPE_CounterClockwise90:
        return BlockPos(z, y, -x);

    default:
        return mirrored ? BlockPos(x, y, z) : pos;
    }
}

BlockPos StructureTemplate::calculateRelativePosition(const StructurePlaceSettings* settings, const BlockPos& pos)
{
    return transform(pos, settings->getMirror(), settings->getRotation());
}

StructureTemplate::MarkerMap StructureTemplate::getMarkers(const BlockPos& pos, StructurePlaceSettings* settings) const
{
    MarkerMap markers;

    BoundingBox* boundingBox = settings->getBoundingBox();

    for (std::vector<StructureBlockInfo*>::const_iterator it = mBlocks.begin(); it != mBlocks.end(); ++it)
    {
        StructureBlockInfo* blockInfo = *it;

        BlockPos blockPos = calculateRelativePosition(settings, blockInfo->mPos).offset(pos);

        if (boundingBox != NULL && !boundingBox->isInside(blockPos))
        {
            continue;
        }

        if (blockInfo->mState->getBlock() == Blocks::structure_block && blockInfo->mNbt != NULL)
        {
            markers.insert(std::make_pair(blockPos, blockInfo->mNbt->getString(L"metadata")));
        }
    }

    return markers;
}

BlockPos StructureTemplate::calculateConnectedPosition(const StructurePlaceSettings* settings, const BlockPos& pos,
                                                       const StructurePlaceSettings* connectedSettings,
                                                       const BlockPos& connectedPos) const
{
    return calculateRelativePosition(settings, pos)
        .subtract(calculateRelativePosition(connectedSettings, connectedPos));
}

Vec3* StructureTemplate::transform(Vec3* pos, Mirror* mirror, Rotation* rotation)
{
    double x = pos->x;
    double y = pos->y;
    double z = pos->z;

    bool mirrored = true;

    switch (mirror->getType())
    {
    case Mirror::eTYPE_LeftRight:
        z = 1.0 - z;
        break;

    case Mirror::eTYPE_FrontBack:
        x = 1.0 - x;
        break;

    default:
        mirrored = false;
        break;
    }

    switch (rotation->getType())
    {
    case Rotation::eTYPE_Clockwise90:
        return Vec3::newTemp(1.0 - z, y, x);

    case Rotation::eTYPE_Clockwise180:
        return Vec3::newTemp(1.0 - x, y, 1.0 - z);

    case Rotation::eTYPE_CounterClockwise90:
        return Vec3::newTemp(z, y, 1.0 - x);

    default:
        return mirrored ? Vec3::newTemp(x, y, z) : pos;
    }
}

void StructureTemplate::placeEntities(Level* level, const BlockPos& pos, Mirror* mirror, Rotation* rotation,
                                      BoundingBox* boundingBox) const
{
    for (std::vector<StructureEntityInfo*>::const_iterator it = mEntities.begin(); it != mEntities.end(); it++)
    {
        StructureEntityInfo* entityInfo = *it;

        BlockPos blockPos = transform(entityInfo->mBlockPos, mirror, rotation).offset(pos);

        if (boundingBox != NULL && !boundingBox->isInside(blockPos))
        {
            continue;
        }

        CompoundTag* nbt = entityInfo->mNbt;

        Vec3* entityPos =
            transform(entityInfo->mPos, mirror, rotation)->add((double)pos.x, (double)pos.y, (double)pos.z);

        ListTag* posTag = new ListTag();
        posTag->add(new DoubleTag(entityPos->x));
        posTag->add(new DoubleTag(entityPos->y));
        posTag->add(new DoubleTag(entityPos->z));

        nbt->put(L"Pos", posTag);

        boost::shared_ptr<Entity> entity;
        entity = EntityIO::newEntity(nbt, level);

        if (entity != NULL)
        {
            float yRot = entity->mirror(mirror);
            yRot = yRot + (entity->mYRot - entity->rotate(rotation));

            entity->moveTo(entityPos->x, entityPos->y, entityPos->z, yRot, entity->mXRot);

            level->addEntity(entity);
        }
    }
}

static BlockPos terrainMatchedPos(Level* level, const BlockPos& pos, int templateY)
{
    LevelChunk* chunk = level->getChunkAt(pos);
    if (chunk == NULL)
        return pos;
    bool flat = level->getLevelData()->getGeneratorType() == LevelType::FLAT;
    return BlockPos(pos.x, chunk->getTerrainHeight(pos.x & 15, pos.z & 15, flat) - 1 + templateY, pos.z);
}

void StructureTemplate::placeInWorld(Level* level, const BlockPos& pos, StructureProcessor* processor,
                                     StructurePlaceSettings* settings, int flags) const
{
    if ((mBlocks.empty() && (settings->isIgnoreEntities() || mEntities.empty())) || mSize.x < 1 || mSize.y < 1
        || mSize.z < 1)
    {
        delete processor;
        return;
    }

    Block* ignoreBlock = settings->getIgnoreBlock();
    BoundingBox* boundingBox = settings->getBoundingBox();

    BlockPos lastColumn(INT_MAX, INT_MAX, INT_MAX);

    for (std::vector<StructureBlockInfo*>::const_iterator it = mBlocks.begin(); it != mBlocks.end(); ++it)
    {
        StructureBlockInfo* templateInfo = *it;

        BlockPos blockPos = calculateRelativePosition(settings, templateInfo->mPos).offset(pos);

        StructureBlockInfo* blockInfo = processor != NULL ? processor->processBlock(level, blockPos, templateInfo)
                                                          : templateInfo;

        if (lastColumn.x != blockPos.x || lastColumn.z != blockPos.z)
        {
            if (!level->hasChunkAt(blockPos) || level->getChunkAt(blockPos)->isEmpty())
            {
                continue;
            }

            lastColumn = blockPos;
        }

        if (blockInfo == NULL)
        {
            continue;
        }

        if (settings->isTerrainMatching())
            blockPos = terrainMatchedPos(level, blockPos, templateInfo->mPos.y);

        if (boundingBox != NULL && !boundingBox->isInside(blockPos))
        {
            continue;
        }

        const BlockState* state = blockInfo->mState->getBlock()->mirror(blockInfo->mState, settings->getMirror());
        state = state->getBlock()->rotate(state, settings->getRotation());
        state = settings->getSwappedBlock(state);

        Block* block = state->getBlock();

        if ((ignoreBlock != NULL && ignoreBlock == block)
            || (settings->isIgnoreStructureBlocks() && block == Blocks::structure_block))
        {
            continue;
        }

        if (settings->getRules() != NULL)
        {
            state = settings->getRules()->apply(level, blockPos, state, *settings->getRulesRandom());
            block = state->getBlock();
        }

        if (settings->isPlacingWaterBelowSeaLevel() && blockPos.y < level->getSeaLevel())
        {
            if (Block::getId(block) == BlockId::AIR)
            {
                block = Blocks::water;
                state = block->defaultBlockState();
            }
            else if (block->canContainLiquid(state))
            {
                level->setExtraBlock(blockPos, Blocks::flowing_water->defaultBlockState(), Block::UPDATE_INVISIBLE,
                                     false);
            }
        }

        if (blockInfo->mNbt != NULL)
        {
            boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(blockPos);

            if (blockEntity)
            {
                if (eTYPE_DERIVED_FROM(BlockEntityType::CONTAINER, blockEntity->GetType()))
                {
                    boost::dynamic_pointer_cast<Container>(blockEntity)->clearContent();
                }

                level->setBlock(blockPos, Blocks::barrier->defaultBlockState(), Block::UPDATE_INVISIBLE, false);
            }
        }

        if (level->setBlockAndData(blockPos.x, blockPos.y, blockPos.z, Block::getId(block),
                                   block->convertBlockStateToLegacyData(state), flags)
            && blockInfo->mNbt != NULL)
        {
            boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(blockPos);

            if (blockEntity)
            {
                blockInfo->mNbt->putInt(L"x", blockPos.x);
                blockInfo->mNbt->putInt(L"y", blockPos.y);
                blockInfo->mNbt->putInt(L"z", blockPos.z);

                blockEntity->load(blockInfo->mNbt);
                blockEntity->mirror(settings->getMirror());
                blockEntity->rotate(settings->getRotation());
            }
        }
    }

    for (std::vector<StructureBlockInfo*>::const_iterator it = mBlocks.begin(); it != mBlocks.end(); ++it)
    {
        StructureBlockInfo* blockInfo = *it;

        if (ignoreBlock != NULL && ignoreBlock == blockInfo->mState->getBlock())
        {
            continue;
        }

        BlockPos blockPos = calculateRelativePosition(settings, blockInfo->mPos).offset(pos);

        if (settings->isTerrainMatching())
        {
            if (!level->hasChunkAt(blockPos))
                continue;
            blockPos = terrainMatchedPos(level, blockPos, blockInfo->mPos.y);
        }

        if (boundingBox != NULL && !boundingBox->isInside(blockPos))
        {
            continue;
        }

        if (!settings->isSkipNeighbourUpdates())
            level->blockUpdated(blockPos, blockInfo->mState->getBlock(), false);

        if (blockInfo->mNbt != NULL)
        {
            boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(blockPos);

            if (blockEntity)
            {
                blockEntity->setChanged();
            }
        }
    }

    if (!settings->isIgnoreEntities())
    {
        placeEntities(level, pos, settings->getMirror(), settings->getRotation(), boundingBox);
    }

    delete processor;
}

void StructureTemplate::placeInWorld(Level* level, const BlockPos& pos, StructurePlaceSettings* settings) const
{
    placeInWorld(level, pos, new BlockRotProcessor(settings, pos), settings, 2);
}

void StructureTemplate::placeInWorldChunk(Level* level, const BlockPos& pos, StructurePlaceSettings* settings) const
{
    settings->updateBoundingBoxFromChunkPos();

    placeInWorld(level, pos, settings);
}

void StructureTemplate::placeInWorld(Level* level, const BlockPos& pos, StructurePlaceSettings* settings,
                                     int flags) const
{
    placeInWorld(level, pos, new BlockRotProcessor(settings, pos), settings, flags);
}

BlockPos StructureTemplate::getSize(Rotation* rotation) const
{
    switch (rotation->getType())
    {
    case Rotation::eTYPE_Clockwise90:
    case Rotation::eTYPE_CounterClockwise90:
        return BlockPos(mSize.z, mSize.y, mSize.x);

    default:
        return mSize;
    }
}

BlockPos StructureTemplate::getZeroPositionWithTransform(const BlockPos& pos, Mirror* mirror, Rotation* rotation,
                                                         int sizeX, int sizeZ)
{
    --sizeX;
    --sizeZ;

    int mirroredX = mirror == Mirror::FRONT_BACK ? sizeX : 0;
    int mirroredZ = mirror == Mirror::LEFT_RIGHT ? sizeZ : 0;

    BlockPos zeroPos = pos;

    switch (rotation->getType())
    {
    case Rotation::eTYPE_None:
        zeroPos = pos.offset(mirroredX, 0, mirroredZ);
        break;

    case Rotation::eTYPE_Clockwise90:
        zeroPos = pos.offset(sizeZ - mirroredZ, 0, mirroredX);
        break;

    case Rotation::eTYPE_Clockwise180:
        zeroPos = pos.offset(sizeX - mirroredX, 0, sizeZ - mirroredZ);
        break;

    case Rotation::eTYPE_CounterClockwise90:
        zeroPos = pos.offset(mirroredZ, 0, sizeX - mirroredX);
        break;

    default:
        break;
    }

    return zeroPos;
}

BlockPos StructureTemplate::getZeroPositionWithTransform(const BlockPos& pos, Mirror* mirror, Rotation* rotation) const
{
    return getZeroPositionWithTransform(pos, mirror, rotation, getSize().x, getSize().z);
}

void StructureTemplate::addWalkers(DataFixerUpper* fixerUpper)
{
    fixerUpper->addWalker(DataFixTypes::eDataFixTypes_Structure, (DataWalker*)new AnonymousDataWalker());
}

void StructureTemplate::load(CompoundTag* tag)
{
    for (std::vector<StructureBlockInfo*>::iterator block = mBlocks.begin(); block != mBlocks.end(); ++block)
    {
        delete *block;
    }

    for (std::vector<StructureEntityInfo*>::iterator entity = mEntities.begin(); entity != mEntities.end(); ++entity)
    {
        delete *entity;
    }

    mEntities.clear();
    mPalette.clear();
    mBlocks.clear();
    mJigsaws.clear();

    ListTag* sizeTag = tag->getList(SIZE_TAG, Tag::TAG_INT);
    mSize = BlockPos(sizeTag->getInt(0), sizeTag->getInt(1), sizeTag->getInt(2));

    mAuthor = tag->getString(AUTHOR_TAG);

    ListTag* paletteTag = tag->getList(PALETTE_TAG, Tag::TAG_COMPOUND);

    for (int i = 0; i < paletteTag->size(); ++i)
    {
        const BlockState* state = NbtUtils::readBlockState(paletteTag->getCompound(i));
        mPalette.push_back(state);
    }

    ListTag* blocksTag = tag->getList(BLOCKS_TAG, Tag::TAG_COMPOUND);

    for (int i = 0; i < blocksTag->size(); ++i)
    {
        CompoundTag* blockTag = blocksTag->getCompound(i);

        ListTag* posTag = blockTag->getList(BLOCK_POS_TAG, Tag::TAG_INT);
        BlockPos blockPos(posTag->getInt(0), posTag->getInt(1), posTag->getInt(2));

        unsigned int paletteIndex = (unsigned int)blockTag->getInt(BLOCK_STATE_TAG);

        const BlockState* state = paletteIndex < mPalette.size() ? mPalette.at(paletteIndex)
                                                                 : Blocks::air->defaultBlockState();

        CompoundTag* blockNbt = blockTag->contains(BLOCK_NBT_TAG) ? blockTag->getCompound(BLOCK_NBT_TAG)->copy() : NULL;

        if (blockNbt != NULL && blockNbt->getString(L"id") == L"minecraft:jigsaw")
        {
            std::wstring facing = L"up";
            if (paletteIndex < (unsigned int)paletteTag->size())
                facing = paletteTag->getCompound(paletteIndex)->getCompound(L"Properties")->getString(L"facing");
            const Direction* direction = Direction::byName(facing);
            mJigsaws.push_back(JigsawInfo(blockPos, direction != NULL ? direction : Direction::UP,
                                          blockNbt->getString(L"attachement_type"),
                                          blockNbt->getString(L"target_pool")));
            const BlockState* finalState = ReadJigsawFinalState(blockNbt->getString(L"final_state"));
            delete blockNbt;
            mBlocks.push_back(new StructureBlockInfo(blockPos, finalState, NULL));
            continue;
        }

        mBlocks.push_back(new StructureBlockInfo(blockPos, state, blockNbt));
    }

    std::sort(mBlocks.begin(), mBlocks.end(), StructureBlockInfo::byColumnSorter());

    ListTag* entitiesTag = tag->getList(ENTITIES_TAG, Tag::TAG_COMPOUND);

    for (int i = 0; i < entitiesTag->size(); ++i)
    {
        CompoundTag* entityTag = entitiesTag->getCompound(i);

        ListTag* posTag = entityTag->getList(ENTITY_POS_TAG, Tag::TAG_DOUBLE);
        Vec3* entityPos = Vec3::newPermanent(posTag->getDouble(0), posTag->getDouble(1), posTag->getDouble(2));

        ListTag* blockPosTag = entityTag->getList(ENTITY_BLOCK_POS_TAG, Tag::TAG_INT);
        BlockPos blockPos(blockPosTag->getInt(0), blockPosTag->getInt(1), blockPosTag->getInt(2));

        if (entityTag->contains(ENTITY_NBT_TAG))
        {
            CompoundTag* entityNbt = entityTag->getCompound(ENTITY_NBT_TAG)->copy();

            mEntities.push_back(new StructureEntityInfo(entityPos, blockPos, entityNbt));
        }
    }
}

const std::vector<StructureTemplate::JigsawInfo>& StructureTemplate::getJigsaws() const
{
    return mJigsaws;
}
