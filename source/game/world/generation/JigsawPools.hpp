#ifndef GAME_WORLD_GENERATION_JIGSAWPOOLS_HPP
#define GAME_WORLD_GENERATION_JIGSAWPOOLS_HPP

#include <string>
#include <vector>

#include "game/world/block/BlockPos.hpp"
#include "game/world/generation/StructureManager.hpp"

class Biome;
class Block;
class BlockState;
class BoundingBox;
class Direction;
class Feature;
class Level;
class Random;
class Rotation;
class StructureManager;

enum EVillageType
{
    eVillageType_Desert = 1,
    eVillageType_Snowy = 6,
    eVillageType_Plains = 0xb,
    eVillageType_Savanna = 0xd,
    eVillageType_Taiga = 0x10
};

class StructurePoolBlockPredicate
{
public:
    virtual ~StructurePoolBlockPredicate() {}
    virtual bool test(const BlockState* state, Level* level, const BlockPos& pos, Random& random) const = 0;
};

class StructurePoolRule
{
public:
    StructurePoolRule(StructurePoolBlockPredicate* input, StructurePoolBlockPredicate* location,
                      const BlockState* output);

    StructurePoolBlockPredicate* mInput;
    StructurePoolBlockPredicate* mLocation;
    const BlockState* mOutput;
};

class StructureRuleList
{
public:
    explicit StructureRuleList(const std::wstring& name);
    void add(StructurePoolBlockPredicate* input, StructurePoolBlockPredicate* location, const BlockState* output);
    const BlockState* apply(Level* level, const BlockPos& pos, const BlockState* state, Random& random) const;

    std::wstring mName;
    std::vector<StructurePoolRule> mRules;
};

class MarkerSpawn
{
public:
    MarkerSpawn(const BlockPos& pos, const std::wstring& name, const std::wstring& event);

    BlockPos mPos;
    std::wstring mName;
    std::wstring mEvent;
};

class StructurePoolElement
{
public:
    enum EKind
    {
        eKind_Empty,
        eKind_Template,
        eKind_Feature
    };
    enum EProjection
    {
        eProjection_Rigid = 0,
        eProjection_TerrainMatching = 1
    };

    class Jigsaw
    {
    public:
        Jigsaw(const BlockPos& pos, const Direction* facing, const std::wstring& attachementType,
               const std::wstring& targetPool);

        BlockPos mPos;
        const Direction* mFacing;
        std::wstring mAttachementType;
        std::wstring mTargetPool;
    };

    StructurePoolElement(const std::wstring& name, EKind kind, eMinecraftStructureTemplate templateType,
                         const StructureRuleList* rules, EProjection projection, Feature* feature);

    const std::wstring& getName() const;
    bool canPlace() const;
    EProjection getProjection() const;
    BlockPos getSize(Rotation* rotation) const;
    BoundingBox* getBoundingBox(const BlockPos& pos, Rotation* rotation) const;
    std::vector<Jigsaw> getJigsaws(const BlockPos& pos, Rotation* rotation) const;
    bool place(Level* level, const BlockPos& pos, Rotation* rotation, BoundingBox* box, Random& random,
               std::vector<MarkerSpawn>& spawns) const;

private:
    void handleDataMarker(Level* level, const std::wstring& marker, const BlockPos& pos,
                          std::vector<MarkerSpawn>& spawns) const;

    std::wstring mName;
    EKind mKind;
    eMinecraftStructureTemplate mTemplateType;
    const StructureRuleList* mRules;
    EProjection mProjection;
    Feature* mFeature;
};

class StructureTemplatePool
{
public:
    StructureTemplatePool(const std::wstring& name, const std::wstring& fallback);
    void add(StructurePoolElement* element, int weight);

    const std::wstring& getName() const;
    const std::wstring& getFallback() const;
    bool isUsable() const;
    StructurePoolElement* getRandomTemplate(Random& random) const;
    std::vector<StructurePoolElement*> getShuffledTemplates(Random& random) const;

private:
    std::wstring mName;
    std::wstring mFallback;
    std::vector<StructurePoolElement*> mTemplates;
};

namespace JigsawPools
{
void bootstrap();
void setStructureManager(StructureManager* structureManager);
StructureTemplatePool* getPool(const std::wstring& name);
StructurePoolElement* getElement(const std::wstring& name);
int getVillageType(Biome* biome);

template <class T> void shuffle(std::vector<T>& list, Random& random);
}

#include "game/util/Random.hpp"

template <class T> void JigsawPools::shuffle(std::vector<T>& list, Random& random)
{
    for (int i = (int)list.size() - 1; i > 0; --i)
    {
        int other = random.nextInt(i);
        if (other != i)
        {
            T value = list[other];
            list[other] = list[i];
            list[i] = value;
        }
    }
}

#endif
