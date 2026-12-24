#include "game/world/block/BlastFurnaceBlockEntity.hpp"

#include "game/core/EntityType.hpp"
#include "game/item/FurnaceRecipes.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"

BlastFurnaceBlockEntity::BlastFurnaceBlockEntity() : FurnaceBlockEntity()
{
    setCooker(1);
}

BlockEntity* BlastFurnaceBlockEntity::create()
{
    return new BlastFurnaceBlockEntity();
}

int BlastFurnaceBlockEntity::getCookTime()
{
    return 100;
}

int BlastFurnaceBlockEntity::getTypeId(bool large)
{
    return ClientboundContainerOpenPacket::BLAST_FURNACE;
}

uint64_t BlastFurnaceBlockEntity::GetType()
{
    return BlockEntityType::BLAST_FURNACE;
}
