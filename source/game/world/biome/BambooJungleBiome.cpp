#include "game/world/biome/BambooJungleBiome.hpp"

#include <cmath>

#include "game/core/EntityType.hpp"
#include "game/core/Mth.hpp"
#include "game/core/PerlinSimplexNoise.hpp"
#include "game/core/PIXNamedEvents.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/biome/BiomeDecorator.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/LeafBlock.hpp"
#include "game/world/block/OldLeafBlock.hpp"
#include "game/world/block/OldLogBlock.hpp"
#include "game/world/block/PlanksBlock.hpp"
#include "game/world/block/TallGrassBlock.hpp"
#include "game/world/generation/BambooFeature.hpp"
#include "game/world/generation/BigTreeFeature.hpp"
#include "game/world/generation/GroundBushFeature.hpp"
#include "game/world/generation/MegaJungleTreeFeature.hpp"
#include "game/world/generation/MelonFeature.hpp"
#include "game/world/generation/PodzolAreaFeature.hpp"
#include "game/world/generation/TallgrassFeature.hpp"
#include "game/world/generation/TreeFeature.hpp"
#include "game/world/generation/VinesFeature.hpp"

static const BlockState* sJungleTrunkState;
static const BlockState* sJungleLeafState;
static const BlockState* sOakLeafState;

BambooJungleBiome::BambooJungleBiome(EBiomeIDs biomeId, BiomeProperties* properties)
    : Biome(biomeId, eBiomeType_Jungle, properties)
{
    mDecorator->treesPerChunk = 5;
    mDecorator->flowersPerChunk = 4;
    mDecorator->grassPerChunk = 150;

    mMonsters.push_back(new MobSpawnerData(2, EntityType::OCELOT, 1, 1));
    mCreatures.push_back(new MobSpawnerData(40, EntityType::PARROT, 1, 2));
    mCreatures.push_back(new MobSpawnerData(10, EntityType::CHICKEN, 4, 4));
    mCreatures.push_back(new MobSpawnerData(40, EntityType::PANDA, 1, 2));

    if (sJungleTrunkState == NULL)
    {
        sJungleTrunkState =
            Blocks::log->defaultBlockState()->setValue(OldLogBlock::VARIANT, PlanksBlock::Variant::JUNGLE);
        sJungleLeafState = Blocks::leaves->defaultBlockState()
                               ->setValue(OldLeafBlock::VARIANT, PlanksBlock::Variant::JUNGLE)
                               ->setValue(LeafBlock::CHECK_DECAY, false);
        sOakLeafState = Blocks::leaves->defaultBlockState()
                            ->setValue(OldLeafBlock::VARIANT, PlanksBlock::Variant::OAK)
                            ->setValue(LeafBlock::CHECK_DECAY, false);
    }
}

AbstractTreeFeature* BambooJungleBiome::getTreeFeature(Random& random)
{
    if (random.nextInt(20) == 0)
        return new BigTreeFeature(false);
    if (random.nextInt(20) < 3)
        return new GroundBushFeature(sJungleTrunkState, sOakLeafState);
    if (random.nextInt(10) < 7)
        return new MegaJungleTreeFeature(false, 10, 20, sJungleTrunkState, sJungleLeafState);
    return new TreeFeature(false, 4 + random.nextInt(7), sJungleTrunkState, sJungleLeafState, true);
}

Feature* BambooJungleBiome::getGrassFeature(Random& random)
{
    if (random.nextInt(4) == 0)
        return new TallgrassFeature(TallGrassBlock::Variant::FERN);
    return new TallgrassFeature(TallGrassBlock::Variant::GRASS);
}

void BambooJungleBiome::decorate(Level* level, Random& random, const BlockPos& pos)
{
    Biome::decorate(level, random, pos);

    float noise = static_cast<float>(
        BIOME_INFO_NOISE->getValue(static_cast<double>(pos.x / 80), static_cast<double>(pos.z / 80)));
    double scaled = (static_cast<double>(noise) + 0.3) * 160.0;
    int count = static_cast<int>(scaled);
    if (static_cast<float>(count) < static_cast<float>(scaled))
        ++count;
    count = Mth::clamp(count, 15, 160);

    BambooFeature bamboo;
    PodzolAreaFeature podzol;
    for (int i = 0; i < count; ++i)
    {
        int x = random.nextInt(16);
        int z = random.nextInt(16);
        BlockPos column = pos.offset(x, 0, z);
        BlockPos bambooPos(column.x, level->getHeightmap(column.x, column.z), column.z);
        if (bamboo.place(level, random, bambooPos) && random.nextFloat() < 0.2F)
            podzol.place(level, random, bambooPos);
    }

    {
        int x = random.nextInt(16) + 8;
        int z = random.nextInt(16) + 8;
        int melonRange = level->getHeightmapPos(pos.offset(x, 0, z)).y * 2;
        int y = melonRange > 0 ? random.nextInt(melonRange) : 0;
        MelonFeature melon;
        melon.place(level, random, pos.offset(x, y, z));
    }

    PIXBeginNamedEvent(0.0F, "Adding vines");
    VinesFeature vines;
    for (int i = 0; i < 50; ++i)
    {
        int vineX = random.nextInt(16) + 8;
        int vineZ = random.nextInt(16) + 8;
        vines.place(level, random, pos.offset(vineX, 64, vineZ));
    }
    PIXEndNamedEvent();
}

Biome::EBiomeBaseClass BambooJungleBiome::getBaseClass()
{
    return eBiomeBaseClass_Jungle;
}
