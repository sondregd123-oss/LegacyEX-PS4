#include "game/world/block/SmokerBlockEntity.hpp"

#include "game/core/EntityType.hpp"
#include "game/item/FurnaceRecipes.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"

SmokerBlockEntity::SmokerBlockEntity() : FurnaceBlockEntity()
{
    setCooker(2);
}

BlockEntity* SmokerBlockEntity::create()
{
    return new SmokerBlockEntity();
}

int SmokerBlockEntity::getCookTime()
{
    return 100;
}

int SmokerBlockEntity::getTypeId(bool large)
{
    return ClientboundContainerOpenPacket::SMOKER;
}

uint64_t SmokerBlockEntity::GetType()
{
    return BlockEntityType::SMOKER;
}
