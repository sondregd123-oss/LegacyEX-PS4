#include "game/world/block/CampfireBlockItem.hpp"

CampfireBlockItem::CampfireBlockItem(Block* block) : BlockItem(block)
{
    setMaxStackSize(1);
}
