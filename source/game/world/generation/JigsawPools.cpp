#include "game/world/generation/JigsawPools.hpp"

#include <boost/shared_ptr.hpp>
#include <boost/unordered_map.hpp>

#include "game/core/BoundingBox.hpp"
#include "game/core/Direction.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/core/Mirror.hpp"
#include "game/core/Rotation.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/util/Random.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelType.hpp"
#include "game/world/LevelData.hpp"
#include "game/world/biome/Biome.hpp"
#include "game/world/biome/DesertBiome.hpp"
#include "game/world/biome/IceBiome.hpp"
#include "game/world/biome/SavannaBiome.hpp"
#include "game/world/biome/TaigaBiome.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/SandStoneBlock.hpp"
#include "game/world/block/TallGrassBlock.hpp"
#include "game/world/chunk/LevelChunk.hpp"
#include "game/world/generation/BlockPileFeature.hpp"
#include "game/world/generation/CactusFeature.hpp"
#include "game/world/generation/CentralSpikedFeature.hpp"
#include "game/world/generation/PineFeature.hpp"
#include "game/world/generation/SavannaTreeFeature.hpp"
#include "game/world/generation/SpruceFeature.hpp"
#include "game/world/generation/StructurePlaceSettings.hpp"
#include "game/world/generation/StructureTemplate.hpp"
#include "game/world/generation/TallgrassFeature.hpp"
#include "game/world/generation/TreeFeature.hpp"
#include "game/data/LevelStorage.hpp"

class AlwaysTruePredicate : public StructurePoolBlockPredicate
{
public:
    virtual bool test(const BlockState*, Level*, const BlockPos&, Random&) const
    {
        return true;
    }
};

class BlockMatchPredicate : public StructurePoolBlockPredicate
{
public:
    explicit BlockMatchPredicate(Block* block) : mBlock(block) {}
    virtual bool test(const BlockState* state, Level*, const BlockPos&, Random&) const
    {
        return state->getBlock() == mBlock;
    }

private:
    Block* mBlock;
};

class BlockMatchRandomPredicate : public StructurePoolBlockPredicate
{
public:
    BlockMatchRandomPredicate(Block* block, float probability) : mBlock(block), mProbability(probability) {}
    virtual bool test(const BlockState* state, Level*, const BlockPos&, Random& random) const
    {
        return state->getBlock() == mBlock && random.nextFloat() < mProbability;
    }

private:
    Block* mBlock;
    float mProbability;
};

class BlockAndBiomeMatchPredicate : public StructurePoolBlockPredicate
{
public:
    BlockAndBiomeMatchPredicate(Block* block, int villageType) : mBlock(block), mVillageType(villageType) {}
    virtual bool test(const BlockState* state, Level* level, const BlockPos& pos, Random&) const
    {
        if (JigsawPools::getVillageType(level->getBiome(pos)) != mVillageType)
            return false;
        return state->getBlock() == mBlock;
    }

private:
    Block* mBlock;
    int mVillageType;
};

StructurePoolRule::StructurePoolRule(StructurePoolBlockPredicate* input, StructurePoolBlockPredicate* location,
                                     const BlockState* output)
    : mInput(input),
      mLocation(location),
      mOutput(output)
{
}

StructureRuleList::StructureRuleList(const std::wstring& name) : mName(name)
{
}

void StructureRuleList::add(StructurePoolBlockPredicate* input, StructurePoolBlockPredicate* location,
                            const BlockState* output)
{
    mRules.push_back(StructurePoolRule(input, location, output));
}

const BlockState* StructureRuleList::apply(Level* level, const BlockPos& pos, const BlockState* state,
                                           Random& random) const
{
    const BlockState* existing = level->getBlockState(pos);
    for (std::vector<StructurePoolRule>::const_iterator it = mRules.begin(); it != mRules.end(); ++it)
    {
        if (it->mInput->test(state, level, pos, random) && it->mLocation->test(existing, level, pos, random))
            return it->mOutput;
    }
    return state;
}

StructurePoolElement::Jigsaw::Jigsaw(const BlockPos& pos, const Direction* facing,
                                     const std::wstring& attachementType, const std::wstring& targetPool)
    : mPos(pos),
      mFacing(facing),
      mAttachementType(attachementType),
      mTargetPool(targetPool)
{
}

StructurePoolElement::StructurePoolElement(const std::wstring& name, EKind kind,
                                           eMinecraftStructureTemplate templateType, const StructureRuleList* rules,
                                           EProjection projection, Feature* feature)
    : mName(name),
      mKind(kind),
      mTemplateType(templateType),
      mRules(rules),
      mProjection(projection),
      mFeature(feature)
{
}

const std::wstring& StructurePoolElement::getName() const
{
    return mName;
}

bool StructurePoolElement::canPlace() const
{
    return mKind != eKind_Empty;
}

StructurePoolElement::EProjection StructurePoolElement::getProjection() const
{
    return mProjection;
}

static StructureManager* sStructureManager = NULL;

void JigsawPools::setStructureManager(StructureManager* structureManager)
{
    sStructureManager = structureManager;
}

static const StructureTemplate* getTemplate(eMinecraftStructureTemplate type)
{
    return sStructureManager->getOrCreate(type);
}

BlockPos StructurePoolElement::getSize(Rotation* rotation) const
{
    if (mKind == eKind_Feature)
        return BlockPos(1, 1, 1);
    if (mKind == eKind_Empty)
        return BlockPos::ZERO;
    return getTemplate(mTemplateType)->getSize(rotation);
}

BoundingBox* StructurePoolElement::getBoundingBox(const BlockPos& pos, Rotation* rotation) const
{
    BlockPos size = getSize(rotation);
    BoundingBox* box = new BoundingBox(0, 0, 0, size.x - 1, size.y - 1, size.z - 1);
    switch (rotation->getType())
    {
    case Rotation::eTYPE_Clockwise90:
        box->move(1 - size.x, 0, 0);
        break;
    case Rotation::eTYPE_Clockwise180:
        box->move(1 - size.x, 0, 1 - size.z);
        break;
    case Rotation::eTYPE_CounterClockwise90:
        box->move(0, 0, 1 - size.z);
        break;
    default:
        break;
    }
    box->move(pos.x, pos.y, pos.z);
    return box;
}

std::vector<StructurePoolElement::Jigsaw> StructurePoolElement::getJigsaws(const BlockPos& pos,
                                                                         Rotation* rotation) const
{
    std::vector<Jigsaw> jigsaws;
    if (mKind == eKind_Feature)
    {
        jigsaws.push_back(Jigsaw(pos, Direction::DOWN, L"minecraft:bottom", L"minecraft:empty"));
        return jigsaws;
    }
    if (mKind == eKind_Empty)
        return jigsaws;

    const std::vector<StructureTemplate::JigsawInfo>& infos = getTemplate(mTemplateType)->getJigsaws();
    for (std::vector<StructureTemplate::JigsawInfo>::const_iterator it = infos.begin(); it != infos.end(); ++it)
    {
        BlockPos jigsawPos = StructureTemplate::transform(it->mPos, Mirror::NONE, rotation).offset(pos);
        const Direction* facing = it->mFacing;
        if (facing->getAxis() != Direction::Axis::Y)
            facing = rotation->rotate(facing);
        jigsaws.push_back(Jigsaw(jigsawPos, facing, it->mAttachementType, it->mTargetPool));
    }
    return jigsaws;
}

static int surfaceY(Level* level, int x, int z)
{
    LevelChunk* chunk = level->getChunkAt(BlockPos(x, 0, z));
    bool flat = level->getLevelData()->getGeneratorType() == LevelType::FLAT;
    return chunk->getTerrainHeight(x & 15, z & 15, flat) - 1;
}

bool StructurePoolElement::place(Level* level, const BlockPos& pos, Rotation* rotation, BoundingBox* box,
                                 Random& random, std::vector<MarkerSpawn>& spawns) const
{
    if (mKind == eKind_Feature)
        return mFeature->place(level, random, pos);
    if (mKind == eKind_Empty)
        return true;

    const StructureTemplate* structureTemplate = getTemplate(mTemplateType);
    StructurePlaceSettings settings;
    settings.setRotation(rotation);
    settings.setBoundingBox(box);
    settings.setIgnoreStructureBlocks(true);
    settings.setTerrainMatching(mProjection == eProjection_TerrainMatching);
    settings.setRules(mRules, &random);
    settings.setSkipNeighbourUpdates(true);
    structureTemplate->placeInWorld(level, pos, &settings, 18);

    StructureTemplate::MarkerMap markers = structureTemplate->getMarkers(pos, &settings);
    for (StructureTemplate::MarkerMap::const_iterator it = markers.begin(); it != markers.end(); ++it)
    {
        BlockPos markerPos = it->first;
        if (mProjection == eProjection_TerrainMatching)
            markerPos = BlockPos(markerPos.x, surfaceY(level, markerPos.x, markerPos.z) + markerPos.y - pos.y,
                                 markerPos.z);
        handleDataMarker(level, it->second, markerPos, spawns);
    }
    return true;
}

MarkerSpawn::MarkerSpawn(const BlockPos& pos, const std::wstring& name, const std::wstring& event)
    : mPos(pos),
      mName(name),
      mEvent(event)
{
}

void StructurePoolElement::handleDataMarker(Level* level, const std::wstring& marker, const BlockPos& pos,
                                            std::vector<MarkerSpawn>& spawns) const
{
    std::wstring name = marker;
    std::wstring event;
    size_t colon = name.find(L':');
    if (colon == std::wstring::npos)
        name = L"minecraft:" + name;
    else
    {
        size_t second = name.find(L':', colon + 1);
        if (second != std::wstring::npos)
        {
            event = name.substr(second + 1);
            name = name.substr(0, second);
        }
    }
    if (name == L"minecraft:villager_v2")
        name = L"minecraft:villager";
    else if (name == L"minecraft:iron_golem")
        name = L"minecraft:villager_golem";

    BlockPos spawnPos = pos;
    if (name == L"minecraft:cat" && level->getBlock(spawnPos) == Blocks::double_wooden_slab)
        spawnPos = spawnPos.below();

    bool noted = false;
    for (size_t i = 0; i < spawns.size(); ++i)
    {
        if (spawns[i].mPos == spawnPos)
        {
            noted = true;
            break;
        }
    }
    if (!noted)
        spawns.push_back(MarkerSpawn(spawnPos, name, event));
    level->setBlock(spawnPos, Blocks::air->defaultBlockState(), Block::UPDATE_CLIENTS, false);
}

StructureTemplatePool::StructureTemplatePool(const std::wstring& name, const std::wstring& fallback)
    : mName(name),
      mFallback(fallback)
{
}

void StructureTemplatePool::add(StructurePoolElement* element, int weight)
{
    for (int i = 0; i < weight; ++i)
        mTemplates.push_back(element);
}

const std::wstring& StructureTemplatePool::getName() const
{
    return mName;
}

const std::wstring& StructureTemplatePool::getFallback() const
{
    return mFallback;
}

bool StructureTemplatePool::isUsable() const
{
    return !mTemplates.empty();
}

StructurePoolElement* StructureTemplatePool::getRandomTemplate(Random& random) const
{
    if (mTemplates.empty())
        return NULL;
    return mTemplates[random.nextInt((int)mTemplates.size())];
}

std::vector<StructurePoolElement*> StructureTemplatePool::getShuffledTemplates(Random& random) const
{
    std::vector<StructurePoolElement*> templates = mTemplates;
    JigsawPools::shuffle(templates, random);
    return templates;
}

typedef boost::unordered_map<std::wstring, StructureRuleList*> RuleLists;
typedef boost::unordered_map<std::wstring, StructurePoolElement*> Elements;
typedef boost::unordered_map<std::wstring, StructureTemplatePool*> Pools;
static RuleLists sRuleLists;
static Elements sElements;
static Pools sPools;

static StructureRuleList* addRuleList(const std::wstring& name)
{
    StructureRuleList* list = new StructureRuleList(name);
    sRuleLists[name] = list;
    return list;
}

static StructureRuleList* getRuleList(const std::wstring& name)
{
    RuleLists::iterator it = sRuleLists.find(name);
    return it != sRuleLists.end() ? it->second : NULL;
}

static void addElement(const std::wstring& name, StructurePoolElement::EKind kind,
                       eMinecraftStructureTemplate templateType, const StructureRuleList* rules,
                       StructurePoolElement::EProjection projection)
{
    sElements[name] = new StructurePoolElement(name, kind, templateType, rules, projection, NULL);
}

static void addFeatureElement(const std::wstring& name, Feature* feature)
{
    sElements[name] = new StructurePoolElement(name, StructurePoolElement::eKind_Feature,
                                               eMinecraftStructureTemplate_Invalid, NULL,
                                               StructurePoolElement::eProjection_Rigid, feature);
}

static StructureTemplatePool* addPool(const std::wstring& name, const std::wstring& fallback)
{
    StructureTemplatePool* pool = new StructureTemplatePool(name, fallback);
    sPools[name] = pool;
    return pool;
}

void JigsawPools::bootstrap()
{
    if (!sPools.empty())
        return;

    StructureRuleList* list;
    list = addRuleList(L"minecraft:cobblestone_building_low_decay");
    list->add(new BlockMatchRandomPredicate(Blocks::cobblestone, 0.1f), new AlwaysTruePredicate(), Blocks::mossy_cobblestone->defaultBlockState());
    list = addRuleList(L"minecraft:cobblestone_building_decay");
    list->add(new BlockMatchRandomPredicate(Blocks::cobblestone, 0.2f), new AlwaysTruePredicate(), Blocks::mossy_cobblestone->defaultBlockState());
    list = addRuleList(L"minecraft:cobblestone_building_high_decay");
    list->add(new BlockMatchRandomPredicate(Blocks::cobblestone, 0.7f), new AlwaysTruePredicate(), Blocks::mossy_cobblestone->defaultBlockState());
    list = addRuleList(L"minecraft:plains_path_decay");
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::water), Blocks::planks->getBlockState(0));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::flowing_water), Blocks::planks->getBlockState(0));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::ice), Blocks::planks->getBlockState(0));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::air), Blocks::air->defaultBlockState());
    list->add(new BlockAndBiomeMatchPredicate(Blocks::grass_path, 1), new BlockMatchPredicate(Blocks::sand), Blocks::sandstone->getBlockState(SandStoneBlock::SMOOTH114->getData()));
    list->add(new BlockMatchRandomPredicate(Blocks::grass_path, 0.025f), new AlwaysTruePredicate(), Blocks::grass->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::grass), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::dirt), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list = addRuleList(L"minecraft:desert_path_decay");
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::air), Blocks::air->defaultBlockState());
    list = addRuleList(L"minecraft:savanna_path_decay");
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::water), Blocks::planks->getBlockState(4));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::flowing_water), Blocks::planks->getBlockState(4));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::ice), Blocks::planks->getBlockState(4));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::air), Blocks::air->defaultBlockState());
    list->add(new BlockAndBiomeMatchPredicate(Blocks::grass_path, 1), new BlockMatchPredicate(Blocks::sand), Blocks::sandstone->getBlockState(SandStoneBlock::SMOOTH114->getData()));
    list->add(new BlockMatchRandomPredicate(Blocks::grass_path, 0.05f), new AlwaysTruePredicate(), Blocks::grass->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::grass), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::dirt), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list = addRuleList(L"minecraft:snowy_path_decay");
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::water), Blocks::planks->getBlockState(1));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::flowing_water), Blocks::planks->getBlockState(1));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::ice), Blocks::planks->getBlockState(1));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::air), Blocks::air->defaultBlockState());
    list->add(new BlockAndBiomeMatchPredicate(Blocks::grass_path, 1), new BlockMatchPredicate(Blocks::sand), Blocks::sandstone->getBlockState(SandStoneBlock::SMOOTH114->getData()));
    list->add(new BlockMatchRandomPredicate(Blocks::grass_path, 0.05f), new AlwaysTruePredicate(), Blocks::grass->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::grass), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::dirt), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list = addRuleList(L"minecraft:taiga_path_decay");
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::water), Blocks::planks->getBlockState(1));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::flowing_water), Blocks::planks->getBlockState(1));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::ice), Blocks::planks->getBlockState(1));
    list->add(new BlockMatchPredicate(Blocks::grass_path), new BlockMatchPredicate(Blocks::air), Blocks::air->defaultBlockState());
    list->add(new BlockAndBiomeMatchPredicate(Blocks::grass_path, 1), new BlockMatchPredicate(Blocks::sand), Blocks::sandstone->getBlockState(SandStoneBlock::SMOOTH114->getData()));
    list->add(new BlockMatchRandomPredicate(Blocks::grass_path, 0.05f), new AlwaysTruePredicate(), Blocks::grass->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::grass), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list->add(new BlockMatchPredicate(Blocks::dirt), new BlockMatchPredicate(Blocks::water), Blocks::water->defaultBlockState());
    list = addRuleList(L"minecraft:wheat_wheat_farm");
    list->add(new BlockMatchPredicate(Blocks::carrots), new AlwaysTruePredicate(), Blocks::wheat->getBlockState(7));
    list = addRuleList(L"minecraft:wheat_potato_farm");
    list->add(new BlockMatchPredicate(Blocks::carrots), new AlwaysTruePredicate(), Blocks::potatoes->getBlockState(7));
    list = addRuleList(L"minecraft:wheat_beet_farm");
    list->add(new BlockMatchPredicate(Blocks::carrots), new AlwaysTruePredicate(), Blocks::beetroots->getBlockState(7));
    list = addRuleList(L"minecraft:potato_potato_farm");
    list->add(new BlockMatchPredicate(Blocks::wheat), new AlwaysTruePredicate(), Blocks::potatoes->getBlockState(7));
    list->add(new BlockMatchPredicate(Blocks::carrots), new AlwaysTruePredicate(), Blocks::potatoes->getBlockState(7));
    list = addRuleList(L"minecraft:potato_beet_farm");
    list->add(new BlockMatchPredicate(Blocks::wheat), new AlwaysTruePredicate(), Blocks::potatoes->getBlockState(7));
    list->add(new BlockMatchPredicate(Blocks::carrots), new AlwaysTruePredicate(), Blocks::beetroots->getBlockState(7));
    list = addRuleList(L"minecraft:potato_carrot_farm");
    list->add(new BlockMatchPredicate(Blocks::wheat), new AlwaysTruePredicate(), Blocks::potatoes->getBlockState(7));
    list = addRuleList(L"minecraft:beet_beet_farm");
    list->add(new BlockMatchPredicate(Blocks::wheat), new AlwaysTruePredicate(), Blocks::beetroots->getBlockState(7));
    list->add(new BlockMatchPredicate(Blocks::carrots), new AlwaysTruePredicate(), Blocks::beetroots->getBlockState(7));
    list = addRuleList(L"minecraft:beet_carrot_farm");
    list->add(new BlockMatchPredicate(Blocks::wheat), new AlwaysTruePredicate(), Blocks::beetroots->getBlockState(7));
    list = addRuleList(L"minecraft:carrot_carrot_farm");
    list->add(new BlockMatchPredicate(Blocks::wheat), new AlwaysTruePredicate(), Blocks::carrots->getBlockState(7));

    addElement(L"minecraft:empty_element", StructurePoolElement::eKind_Empty, eMinecraftStructureTemplate_Invalid, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_fountain_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTownCentersPlainsFountain01, getRuleList(L"minecraft:cobblestone_building_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_meeting_point_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTownCentersPlainsMeetingPoint1, getRuleList(L"minecraft:cobblestone_building_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_meeting_point_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTownCentersPlainsMeetingPoint2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_meeting_point_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTownCentersPlainsMeetingPoint3, getRuleList(L"minecraft:cobblestone_building_high_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_meeting_point_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaTownCentersSavannaMeetingPoint1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_meeting_point_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaTownCentersSavannaMeetingPoint2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_meeting_point_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaTownCentersSavannaMeetingPoint3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_meeting_point_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaTownCentersSavannaMeetingPoint4, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_meeting_point_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyTownCentersSnowyMeetingPoint1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_meeting_point_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyTownCentersSnowyMeetingPoint2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_meeting_point_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyTownCentersSnowyMeetingPoint3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_meeting_point_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTownCentersTaigaMeetingPoint1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_meeting_point_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTownCentersTaigaMeetingPoint2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_meeting_point_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertTownCentersDesertMeetingPoint1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_meeting_point_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertTownCentersDesertMeetingPoint2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_meeting_point_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertTownCentersDesertMeetingPoint3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_corner_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCorner01, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_corner_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCorner02, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_corner_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCorner03, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_straight_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsStraight01, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_straight_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsStraight02, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_straight_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsStraight03, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_straight_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsStraight04, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_straight_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsStraight05, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_straight_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsStraight06, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_crossroad_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCrossroad01, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_crossroad_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCrossroad02, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_crossroad_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCrossroad03, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_crossroad_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCrossroad04, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_crossroad_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCrossroad05, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_crossroad_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsCrossroad06, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_turn_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsStreetsTurn01, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_corner_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCorner01, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_corner_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCorner03, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight02, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight04, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight05, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight06, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_8", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight08, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_9", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight09, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_10", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight10, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_straight_11", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsStraight11, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_crossroad_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCrossroad02, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_crossroad_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCrossroad03, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_crossroad_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCrossroad04, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_crossroad_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCrossroad05, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_crossroad_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCrossroad06, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_crossroad_7", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsCrossroad07, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_split_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsSplit01, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_split_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsSplit02, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_turn_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaStreetsTurn01, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_corner_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCorner01, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_corner_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCorner02, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_corner_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCorner03, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_square_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsSquare01, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_straight_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsStraight01, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_straight_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsStraight02, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_straight_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsStraight03, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_straight_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsStraight04, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_straight_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsStraight06, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_straight_8", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsStraight08, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_crossroad_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCrossroad02, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_crossroad_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCrossroad03, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_crossroad_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCrossroad04, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_crossroad_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCrossroad05, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_crossroad_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsCrossroad06, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_turn_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyStreetsTurn01, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_corner_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCorner01, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_corner_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCorner02, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_corner_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCorner03, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_straight_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsStraight01, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_straight_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsStraight02, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_straight_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsStraight03, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_straight_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsStraight04, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_straight_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsStraight05, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_straight_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsStraight06, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_crossroad_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCrossroad01, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_crossroad_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCrossroad02, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_crossroad_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCrossroad04, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_crossroad_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCrossroad05, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_crossroad_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsCrossroad06, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_turn_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaStreetsTurn01, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_corner_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsCorner01, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_corner_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsCorner02, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_straight_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsStraight01, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_straight_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsStraight02, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_straight_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsStraight03, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_crossroad_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsCrossroad01, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_crossroad_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsCrossroad02, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_crossroad_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsCrossroad03, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_square_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsSquare01, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_square_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsSquare02, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_turn_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertStreetsTurn01, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse3, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse4, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse5, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse6, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_7", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse7, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_house_8", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallHouse8, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_medium_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsMediumHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_medium_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsMediumHouse2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_big_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsBigHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_butcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsButcherShop1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_butcher_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsButcherShop2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_toolsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsToolSmith1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_fletcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsFletcherHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_shepherds_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsShepherdsHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_armorer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsArmorerHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_fisher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsFisherCottage1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_tannery_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsTannery1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_cartographer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsCartographer1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_library_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLibrary1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_library_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLibrary2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_mason_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsMasonsHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_weaponsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsWeaponsmith1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_temple_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsTemple3, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_temple_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsTemple4, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_stable_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsStable1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_stable_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsStable2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_ww", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:wheat_wheat_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_wp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:wheat_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_wb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:wheat_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_pb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:potato_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_pc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:potato_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_bc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:beet_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_large_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsLargeFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_ww", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:wheat_wheat_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_wp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:wheat_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_wb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:wheat_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_pb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:potato_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_pc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:potato_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_bc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:beet_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_small_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsSmallFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_animal_pen_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsAnimalPen1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_animal_pen_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsAnimalPen2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_animal_pen_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsAnimalPen3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_acessory_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsAccessory1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_meeting_point_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsMeetingPoint4, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_meeting_point_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsHousesPlainsMeetingPoint5, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse4, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse5, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse6, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_7", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse7, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_house_8", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallHouse8, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_medium_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaMediumHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_medium_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaMediumHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_butchers_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaButchersShop1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_butchers_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaButchersShop2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_toolsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaToolSmith1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_fletcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaFletcherHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_shepherd_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaShepherd1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_armorer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaArmorer1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_fisher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaFisherCottage1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_tannery_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaTannery1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_cartographer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaCartographer1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_library_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLibrary1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_mason_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaMason1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_weaponsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaWeaponsmith1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_weaponsmith_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaWeaponsmith2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_temple_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaTemple1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_temple_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaTemple2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_ww", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:wheat_wheat_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_wp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:wheat_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_wb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:wheat_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_pb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:potato_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_pc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:potato_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_bc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:beet_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_2_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_2_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm2, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_2_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm2, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_large_farm_2_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaLargeFarm2, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_farm_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallFarm, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_farm_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallFarm, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_farm_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallFarm, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_small_farm_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaSmallFarm, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_animal_pen_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaAnimalPen1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_animal_pen_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaAnimalPen2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_animal_pen_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaHousesSavannaAnimalPen3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse4, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse5, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse6, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_7", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse7, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_small_house_8", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowySmallHouse8, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_medium_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyMediumHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_medium_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyMediumHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_medium_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyMediumHouse3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_butchers_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyButchersShop1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_butchers_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyButchersShop2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_toolsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyToolSmith1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_fletcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFletcherHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_shepherds_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyShepherdsHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_armorer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyArmorerHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_armorer_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyArmorerHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_fisher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFisherCottage, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_tannery_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyTannery1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_cartographer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyCartographerHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_library_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyLibrary1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_masons_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyMasonsHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_masons_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyMasonsHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_weaponsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyWeaponSmith1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_temple_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyTemple1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_2_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_2_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm2, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_2_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm2, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_farm_2_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyFarm2, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_animal_pen_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyAnimalPen1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_animal_pen_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowyHousesSnowyAnimalPen2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_small_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaSmallHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_small_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaSmallHouse2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_small_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaSmallHouse3, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_small_house_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaSmallHouse4, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_small_house_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaSmallHouse5, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_medium_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaMediumHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_medium_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaMediumHouse2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_medium_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaMediumHouse3, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_medium_house_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaMediumHouse4, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_butcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaButcherShop1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_toolsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaToolSmith1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_fletcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaFletcherHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_shepherds_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaShepherdsHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_armorer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaArmorerHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_armorer_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaArmorerHouse2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_fisher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaFisherCottage1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_tannery_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaTannery1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_cartographer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaCartographerHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_library_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLibrary1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_masons_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaMasonsHouse1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_weaponsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaWeaponsmith1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_weaponsmith_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaWeaponsmith2, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_temple_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaTemple1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_2_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_2_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm2, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_2_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm2, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_large_farm_2_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaLargeFarm2, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_small_farm_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaSmallFarm1, getRuleList(L"minecraft:cobblestone_building_low_decay"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_animal_pen_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaHousesTaigaAnimalPen1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse4, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse5, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_6", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse6, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_7", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse7, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_small_house_8", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertSmallHouse8, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_medium_house_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertMediumHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_medium_house_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertMediumHouse2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_butcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertButcherShop1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_toolsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertToolSmith1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_fletcher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFletcherHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_shepherd_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertShepherdHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_armorer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertArmorer1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_fisher_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFisher1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_tannery_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertTannery1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_cartographer_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertCartographerHouse1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_library_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertLibrary1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_mason_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertMason1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_weaponsmith_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertWeaponsmith1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_temple_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertTemple1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_temple_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertTemple2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_2_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_2_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm2, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_2_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm2, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_farm_2_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertFarm2, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_large_farm_1_wc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertLargeFarm1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_large_farm_1_pp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertLargeFarm1, getRuleList(L"minecraft:potato_potato_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_large_farm_1_bb", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertLargeFarm1, getRuleList(L"minecraft:beet_beet_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_large_farm_1_cc", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertLargeFarm1, getRuleList(L"minecraft:carrot_carrot_farm"), StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_animal_pen_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertAnimalPen1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_animal_pen_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertHousesDesertAnimalPen2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:plains_terminator_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator01, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_terminator_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator02, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_terminator_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator03, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_terminator_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator04, getRuleList(L"minecraft:plains_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_terminator_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator01, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_terminator_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator02, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_terminator_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator03, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_terminator_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator04, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:savanna_terminator_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaTerminatorsTerminator05, getRuleList(L"minecraft:savanna_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_terminator_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertTerminatorsTerminator01, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:desert_terminator_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertTerminatorsTerminator02, getRuleList(L"minecraft:desert_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_terminator_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator01, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_terminator_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator02, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_terminator_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator03, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:snowy_terminator_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator04, getRuleList(L"minecraft:snowy_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_terminator_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator01, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_terminator_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator02, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_terminator_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator03, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:taiga_terminator_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsTerminatorsTerminator04, getRuleList(L"minecraft:taiga_path_decay"), StructurePoolElement::eProjection_TerrainMatching);
    addElement(L"minecraft:plains_lamp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillagePlainsPlainsLamp1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:savanna_lamp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSavannaSavannaLampPost01, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_lamp_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowySnowyLampPost01, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_lamp_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowySnowyLampPost02, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:snowy_lamp_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageSnowySnowyLampPost03, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:desert_lamp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageDesertDesertLamp1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_lamp", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTaigaLampPost1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_decoration_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTaigaDecoration1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_decoration_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTaigaDecoration2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_decoration_3", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTaigaDecoration3, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_decoration_4", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTaigaDecoration4, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:taiga_decoration_5", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageTaigaTaigaDecoration5, NULL, StructurePoolElement::eProjection_Rigid);
    addFeatureElement(L"minecraft:oak_tree", new TreeFeature(false));
    addFeatureElement(L"minecraft:savanna_tree", new SavannaTreeFeature(false));
    addFeatureElement(L"minecraft:spruce_tree", new SpruceFeature(false));
    addFeatureElement(L"minecraft:pine_tree", new PineFeature());
    addFeatureElement(L"minecraft:fern", new TallgrassFeature(TallGrassBlock::Variant::FERN));
    addFeatureElement(L"minecraft:cactus", new CactusFeature());
    addFeatureElement(L"minecraft:melon_pile", new BlockPileFeature(Blocks::melon_block));
    addFeatureElement(L"minecraft:pumpkin_pile", new BlockPileFeature(Blocks::pumpkin));
    addFeatureElement(L"minecraft:hay_pile", new BlockPileFeature(Blocks::hay_block));
    addFeatureElement(L"minecraft:snow_pile", new BlockPileFeature(Blocks::snow));
    addFeatureElement(L"minecraft:ice_pile", new BlockPileFeature(Blocks::packed_ice));
    addFeatureElement(L"minecraft:sweet_berry_bush", new CentralSpikedFeature(Blocks::sweet_berry_bush));
    addElement(L"minecraft:animals_cow", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonAnimalsCows1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:animals_pig", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonAnimalsPigs1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:animals_horses_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonAnimalsHorses1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:animals_horses_2", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonAnimalsHorses2, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:animals_sheep_1", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonAnimalsSheep1, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:animals_cat", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonAnimalsCat, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:well", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonWellBottom, NULL, StructurePoolElement::eProjection_Rigid);
    addElement(L"minecraft:villagers", StructurePoolElement::eKind_Template, eMinecraftStructureTemplate_VillageCommonVillager, NULL, StructurePoolElement::eProjection_Rigid);

    StructureTemplatePool* pool;
    pool = addPool(L"minecraft:village/plains/town_centers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:plains_fountain_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_meeting_point_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_meeting_point_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_meeting_point_3"), 1);
    pool = addPool(L"minecraft:village/savanna/town_centers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:savanna_meeting_point_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_meeting_point_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_meeting_point_3"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_meeting_point_4"), 3);
    pool = addPool(L"minecraft:village/snowy/town_centers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:snowy_meeting_point_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_meeting_point_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_meeting_point_3"), 3);
    pool = addPool(L"minecraft:village/taiga/town_centers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:taiga_meeting_point_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_meeting_point_2"), 2);
    pool = addPool(L"minecraft:village/desert/town_centers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:desert_meeting_point_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_meeting_point_2"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_meeting_point_3"), 1);
    pool = addPool(L"minecraft:village/plains/streets", L"minecraft:village/plains/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:plains_corner_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_corner_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_corner_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_straight_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_straight_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_straight_3"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:plains_straight_4"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:plains_straight_5"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_straight_6"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_crossroad_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_crossroad_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_crossroad_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_crossroad_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_crossroad_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_crossroad_6"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_turn_1"), 3);
    pool = addPool(L"minecraft:village/savanna/streets", L"minecraft:village/savanna/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:savanna_corner_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_corner_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_4"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_5"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_6"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_8"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_9"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_10"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_straight_11"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_crossroad_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_crossroad_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_crossroad_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_crossroad_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_crossroad_6"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_crossroad_7"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_split_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_split_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_turn_1"), 3);
    pool = addPool(L"minecraft:village/snowy/streets", L"minecraft:village/snowy/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:snowy_corner_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_corner_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_corner_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_square_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_straight_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_straight_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_straight_3"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_straight_4"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_straight_6"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_straight_8"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_crossroad_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_crossroad_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_crossroad_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_crossroad_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_crossroad_6"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_turn_1"), 3);
    pool = addPool(L"minecraft:village/taiga/streets", L"minecraft:village/taiga/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:taiga_corner_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_corner_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_corner_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_straight_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_straight_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_straight_3"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_straight_4"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_straight_5"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_straight_6"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_crossroad_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_crossroad_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_crossroad_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_crossroad_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_crossroad_6"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_turn_1"), 3);
    pool = addPool(L"minecraft:village/desert/streets", L"minecraft:village/desert/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:desert_corner_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_corner_2"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_straight_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:desert_straight_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:desert_straight_3"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_crossroad_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_crossroad_2"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_crossroad_3"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_square_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_square_2"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:desert_turn_1"), 3);
    pool = addPool(L"minecraft:village/plains/houses", L"minecraft:village/plains/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_2"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_3"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_4"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_5"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_6"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_7"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_house_8"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:plains_medium_house_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_medium_house_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_big_house_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_butcher_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_butcher_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_toolsmith_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_fletcher_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_shepherds_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_armorer_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_fisher_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_tannery_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_cartographer_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_library_1"), 6);
    pool->add(JigsawPools::getElement(L"minecraft:plains_library_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_mason_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_weaponsmith_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_temple_3"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_temple_4"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_stable_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_stable_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_ww"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_wp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_wb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_pb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_pc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_bc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_large_farm_1_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_ww"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_wp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_wb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_pb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_pc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_bc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_small_farm_1_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_animal_pen_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_animal_pen_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_animal_pen_3"), 8);
    pool->add(JigsawPools::getElement(L"minecraft:plains_acessory_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:plains_meeting_point_4"), 6);
    pool->add(JigsawPools::getElement(L"minecraft:plains_meeting_point_5"), 2);
    pool = addPool(L"minecraft:village/savanna/houses", L"minecraft:village/savanna/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_3"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_4"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_5"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_6"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_7"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_house_8"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_medium_house_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_medium_house_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_butchers_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_butchers_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_toolsmith_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_fletcher_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_shepherd_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_armorer_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_fisher_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_tannery_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_cartographer_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_library_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_mason_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_weaponsmith_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_weaponsmith_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_temple_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_temple_2"), 6);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_ww"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_wp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_wb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_pb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_pc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_bc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_1_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_2_wc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_2_pp"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_2_bb"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_large_farm_2_cc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_farm_wc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_farm_pp"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_farm_bb"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_small_farm_cc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_animal_pen_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_animal_pen_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_animal_pen_3"), 4);
    pool = addPool(L"minecraft:village/snowy/houses", L"minecraft:village/snowy/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_6"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_7"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_small_house_8"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_medium_house_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_medium_house_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_medium_house_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_butchers_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_butchers_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_toolsmith_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_fletcher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_shepherds_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_armorer_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_armorer_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_fisher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_tannery_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_cartographer_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_library_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_masons_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_masons_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_weaponsmith_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_temple_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_1_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_1_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_1_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_1_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_2_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_2_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_2_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_farm_2_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_animal_pen_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_animal_pen_2"), 2);
    pool = addPool(L"minecraft:village/taiga/houses", L"minecraft:village/taiga/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:taiga_small_house_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_small_house_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_small_house_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_small_house_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_small_house_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_medium_house_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_medium_house_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_medium_house_3"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_medium_house_4"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_butcher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_toolsmith_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_fletcher_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_shepherds_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_armorer_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_armorer_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_fisher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_tannery_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_cartographer_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_library_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_masons_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_weaponsmith_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_weaponsmith_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_temple_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_1_wc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_1_pp"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_1_bb"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_1_cc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_2_wc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_2_pp"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_2_bb"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_large_farm_2_cc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_small_farm_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_animal_pen_1"), 2);
    pool = addPool(L"minecraft:village/desert/houses", L"minecraft:village/desert/terminators");
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_4"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_5"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_6"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_7"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_small_house_8"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_medium_house_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_medium_house_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_butcher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_toolsmith_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_fletcher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_shepherd_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_armorer_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_fisher_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_tannery_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_cartographer_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_library_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_mason_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_weaponsmith_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_temple_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_temple_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_1_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_1_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_1_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_1_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_2_wc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_2_pp"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_2_bb"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_farm_2_cc"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_large_farm_1_wc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_large_farm_1_pp"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_large_farm_1_bb"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_large_farm_1_cc"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_animal_pen_1"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:desert_animal_pen_2"), 2);
    pool = addPool(L"minecraft:village/plains/terminators", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:plains_terminator_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_terminator_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_terminator_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:plains_terminator_4"), 1);
    pool = addPool(L"minecraft:village/savanna/terminators", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:savanna_terminator_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_terminator_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_terminator_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_terminator_4"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_terminator_5"), 1);
    pool = addPool(L"minecraft:village/snowy/terminators", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:snowy_terminator_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_terminator_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_terminator_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_terminator_4"), 1);
    pool = addPool(L"minecraft:village/taiga/terminators", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:taiga_terminator_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_terminator_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_terminator_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_terminator_4"), 1);
    pool = addPool(L"minecraft:village/desert/terminators", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:desert_terminator_1"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:desert_terminator_2"), 1);
    pool = addPool(L"minecraft:village/plains/trees", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:oak_tree"), 1);
    pool = addPool(L"minecraft:village/savanna/trees", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:savanna_tree"), 1);
    pool = addPool(L"minecraft:village/snowy/trees", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:spruce_tree"), 1);
    pool = addPool(L"minecraft:village/plains/decor", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:plains_lamp"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:oak_tree"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:hay_pile"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:empty_element"), 3);
    pool = addPool(L"minecraft:village/savanna/decor", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:savanna_lamp"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:savanna_tree"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:hay_pile"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:melon_pile"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:empty_element"), 4);
    pool = addPool(L"minecraft:village/snowy/decor", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:snowy_lamp_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_lamp_2"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snowy_lamp_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:spruce_tree"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:snow_pile"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:ice_pile"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:empty_element"), 9);
    pool = addPool(L"minecraft:village/taiga/decor", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:taiga_lamp"), 10);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_decoration_1"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_decoration_2"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_decoration_3"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_decoration_4"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:taiga_decoration_5"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:pine_tree"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:pumpkin_pile"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:fern"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:sweet_berry_bush"), 1);
    pool->add(JigsawPools::getElement(L"minecraft:empty_element"), 4);
    pool = addPool(L"minecraft:village/desert/decor", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:desert_lamp"), 10);
    pool->add(JigsawPools::getElement(L"minecraft:cactus"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:hay_pile"), 4);
    pool->add(JigsawPools::getElement(L"minecraft:empty_element"), 10);
    pool = addPool(L"minecraft:village/common/well_bottom", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:well"), 1);
    pool = addPool(L"minecraft:village/common/animals", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:animals_cow"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:animals_pig"), 7);
    pool->add(JigsawPools::getElement(L"minecraft:animals_horses_1"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:animals_horses_2"), 2);
    pool->add(JigsawPools::getElement(L"minecraft:animals_sheep_1"), 2);
    pool = addPool(L"minecraft:village/common/sheep", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:animals_sheep_1"), 1);
    pool = addPool(L"minecraft:village/common/butcher_animals", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:animals_cow"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:animals_pig"), 3);
    pool->add(JigsawPools::getElement(L"minecraft:animals_sheep_1"), 2);
    pool = addPool(L"minecraft:village/common/cats", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:animals_cat"), 1);
    pool = addPool(L"minecraft:village/plains/villagers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:villagers"), 1);
    pool = addPool(L"minecraft:village/savanna/villagers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:villagers"), 1);
    pool = addPool(L"minecraft:village/snowy/villagers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:villagers"), 1);
    pool = addPool(L"minecraft:village/taiga/villagers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:villagers"), 1);
    pool = addPool(L"minecraft:village/desert/villagers", L"minecraft:empty");
    pool->add(JigsawPools::getElement(L"minecraft:villagers"), 1);
}

StructureTemplatePool* JigsawPools::getPool(const std::wstring& name)
{
    Pools::iterator it = sPools.find(name);
    return it != sPools.end() ? it->second : NULL;
}

StructurePoolElement* JigsawPools::getElement(const std::wstring& name)
{
    Elements::iterator it = sElements.find(name);
    return it != sElements.end() ? it->second : NULL;
}

int JigsawPools::getVillageType(Biome* biome)
{
    if (dynamic_cast<DesertBiome*>(biome) != NULL)
        return eVillageType_Desert;
    if (dynamic_cast<TaigaBiome*>(biome) != NULL)
        return eVillageType_Taiga;
    if (dynamic_cast<IceBiome*>(biome) != NULL)
        return eVillageType_Snowy;
    if (dynamic_cast<SavannaBiome*>(biome) != NULL)
        return eVillageType_Savanna;
    return eVillageType_Plains;
}
