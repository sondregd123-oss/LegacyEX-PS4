#include "game/world/block/BlockEntityShulkerBoxColorFix.hpp"

#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

BlockEntityShulkerBoxColorFix::~BlockEntityShulkerBoxColorFix()
{
}

int BlockEntityShulkerBoxColorFix::getVersion()
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        return 1023;
#endif
    return 813;
}

CompoundTag* BlockEntityShulkerBoxColorFix::fix(CompoundTag* tag)
{
    if (tag->getString(L"id") == L"minecraft:shulker")
    {
        tag->remove(L"Color");
    }

#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled() && tag->getString(L"id") == L"minecraft:purple_shulker_box")
        tag->putString(L"id", L"minecraft:undyed_shulker_box");
#endif

    return tag;
}
