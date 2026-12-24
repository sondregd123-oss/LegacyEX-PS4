#ifndef GAME_WORLD_GENERATION_PILLAGEROUTPOSTPIECES_HPP
#define GAME_WORLD_GENERATION_PILLAGEROUTPOSTPIECES_HPP

#include <string>
#include <vector>

#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/TemplateStructurePiece.hpp"

class BoundingBox;
class DataInputStream;
class DataOutputStream;
class Dimension;
class GenericOverworldLevelSource;
class Level;
class LevelChunk;
class Random;
class Rotation;
class StructureManager;

class PillagerOutpostPiece : public TemplateStructurePiece
{
public:
    PillagerOutpostPiece();
    PillagerOutpostPiece(StructureManager* structureManager, int templateType, const BlockPos& position,
                         Rotation* rotation, float integrity, bool isFeature, Dimension* dimension,
                         GenericOverworldLevelSource* levelSource);
    static StructurePiece* Create();
    static void loadStatic();

    virtual EStructurePiece GetType();
    virtual void addAdditionalSaveData(DataOutputStream* output);
    virtual void readAdditionalSaveData(DataInputStream* input, StructureManager* structureManager);
    virtual bool postProcess(Level* level, Random& random, BoundingBox* box);
    virtual void spawnEntities(Level* level, Random& random, BoundingBox* box);
    virtual void addSpawnAreas(LevelChunk* chunk);
    virtual void handleDataMarker(const std::wstring& marker, const BlockPos& position, Level* level, Random& random,
                                  BoundingBox* box);

    void setLevelSource(GenericOverworldLevelSource* levelSource);

private:
    bool findHeight(Level* level);
    void spawnMobs(unsigned long long type, Level* level, const std::vector<BlockPos>& positions, bool captain);
    void setupTemplate(StructureManager* structureManager);

    std::vector<BlockPos> mPillagerPositions;
    std::vector<BlockPos> mCaptainPositions;
    std::vector<BlockPos> mGolemPositions;
    int mTemplateType;
    Rotation* mRotation;
    float mIntegrity;
    bool mIsFeature;
    bool mHeightSet;
    GenericOverworldLevelSource* mLevelSource;
};

namespace PillagerOutpostPieces
{
void addPieces(StructureManager* structureManager, const BlockPos& position, Rotation* rotation,
               std::vector<StructurePiece*>& pieces, Random& random, Dimension* dimension,
               GenericOverworldLevelSource* levelSource);
}

#endif
