#include "game/entity/mob/EntityCatSplitFix.hpp"

EntityCatSplitFix::~EntityCatSplitFix()
{
}

int EntityCatSplitFix::getVersion()
{
    return 1023;
}

CompoundTag* EntityCatSplitFix::fix(CompoundTag* tag)
{
    if (CheckID(tag, L"minecraft:ocelot"))
    {
        int catType = tag->getInt(L"CatType");
        if (catType >= 1 && catType <= 3)
            tag->putString(L"id", L"minecraft:cat");
    }

    return tag;
}
