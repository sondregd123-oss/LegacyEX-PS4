#ifndef GAME_WORLD_GENERATION_JIGSAWPLACEMENT_HPP
#define GAME_WORLD_GENERATION_JIGSAWPLACEMENT_HPP

#include <string>
#include <vector>

#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/JigsawPools.hpp"
#include "game/world/generation/StructurePiece.hpp"

class BoundingBox;
class DataInputStream;
class DataOutputStream;
class GenericOverworldLevelSource;
class Level;
class Random;
class Rotation;
class StructureManager;
class StructurePoolElement;

class VillagePiece : public StructurePiece
{
public:
    VillagePiece();
    VillagePiece(StructurePoolElement* element, const BlockPos& position, Rotation* rotation, BoundingBox* box,
                 int villageType);
    static StructurePiece* Create();
    static void loadStatic();

    virtual EStructurePiece GetType();
    virtual void addAdditionalSaveData(DataOutputStream* output);
    virtual void readAdditionalSaveData(DataInputStream* input, StructureManager* structureManager);
    virtual bool postProcess(Level* level, Random& random, BoundingBox* box);
    virtual void spawnEntities(Level* level, Random& random, BoundingBox* box);
    virtual void move(int x, int y, int z);

    StructurePoolElement* getElement() const;
    const BlockPos& getPosition() const;
    Rotation* getElementRotation() const;
    int getVillageType() const;

private:
    void fillColumnBelow(Level* level, const BlockPos& pos, BoundingBox* box, const BlockState* state,
                         Random& random);

    StructurePoolElement* mElement;
    BlockPos mPosition;
    Rotation* mElementRotation;
    int mVillageType;
    std::vector<MarkerSpawn> mMarkerSpawns;
};

namespace JigsawPlacement
{
void addVillagePieces(Level* level, GenericOverworldLevelSource* source, Random& random, int chunkX, int chunkZ,
                      int maxDepth, std::vector<StructurePiece*>& pieces);
}

#endif
