#include "game/entity/mob/EntityShulkerColorFix.hpp"

#include <string>

#include "game/data/CompoundTag.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

EntityShulkerColorFix::~EntityShulkerColorFix()
{
}

int EntityShulkerColorFix::getVersion()
{
    return 510;
}

CompoundTag* EntityShulkerColorFix::fix(CompoundTag* tag)
{
    if (tag->getString(L"id") == L"minecraft:shulker")
    {
#ifdef MINECRAFT_PC
        if (PcUpdate114Enabled())
        {
            int color = 16;
            if (tag->contains(L"Color", Tag::TAG_ANY_NUMERIC))
            {
                color = tag->getByte(L"Color");
                if (color == 10)
                    color = 16;
            }
            tag->putInt(L"Color", color);
            return tag;
        }
#endif
        if (!tag->contains(L"Color", Tag::TAG_ANY_NUMERIC))
        {
            tag->putByte(L"Color", 10);
        }
    }

    return tag;
}
