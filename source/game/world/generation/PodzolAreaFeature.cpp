#include "game/world/generation/PodzolAreaFeature.hpp"

#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirtBlock.hpp"
#include "game/world/block/EnumProperty.hpp"

PodzolAreaFeature::PodzolAreaFeature() : Feature(false)
{
}

bool PodzolAreaFeature::place(Level* level, Random& random, const BlockPos& origin)
{
    int radius = random.nextInt(4) + 1;
    int placed = 0;
    for (int x = origin.x - radius; x <= origin.x + radius; ++x)
    {
        for (int z = origin.z - radius; z <= origin.z + radius; ++z)
        {
            int dx = x - origin.x;
            int dz = z - origin.z;
            if (dx * dx + dz * dz > radius * radius)
                continue;
            BlockPos pos(x, origin.y - 1, z);
            Block* block = level->getBlock(pos);
            if (block != Blocks::dirt && block != Blocks::grass)
                continue;
            const BlockState* podzol =
                Blocks::dirt->defaultBlockState()->setValue(DirtBlock::VARIANT, DirtBlock::Variant::PODZOL);
            setBlock(level, pos, podzol, 0);
            ++placed;
        }
    }
    return placed > 0;
}
