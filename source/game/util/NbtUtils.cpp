#include "game/util/NbtUtils.hpp"
#ifdef MINECRAFT_PC
#include "game/world/block/BellBlock.hpp"
#include "game/world/block/HalfSlabBlock.hpp"
#include "game/world/block/PrismarineSlabBlock.hpp"
#include "platform/pc/PcUpdate114.hpp"
#endif

#include <typeinfo>
#include <vector>

#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/data/Tag.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Property.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/PlanksBlock.hpp"
#include "game/world/block/SandStoneBlock.hpp"
#include "game/world/block/StoneBlock.hpp"
#include "game/world/block/StoneBrickBlock.hpp"

bool NbtUtils::compareNbt(Tag* first, Tag* second, bool compareLists)
{
    if (first == second)
        return true;
    if (first == NULL)
        return true;
    if (second == NULL)
        return false;
    if (typeid(first) != typeid(second))
        return false;
    if (dynamic_cast<CompoundTag*>(first) != NULL)
    {
        CompoundTag* firstCompound = dynamic_cast<CompoundTag*>(first);
        CompoundTag* secondCompound = dynamic_cast<CompoundTag*>(second);
        std::vector<std::wstring>* keys = firstCompound->getAllKeys();
        std::vector<std::wstring>::const_iterator it;
        for (it = keys->begin(); it != keys->end(); ++it)
        {
            std::wstring key = *it;
            Tag* firstChild = firstCompound->get(key);
            Tag* secondChild = secondCompound->get(key);
            if (!compareNbt(firstChild, secondChild, compareLists))
                return false;
        }
        delete keys;
        return true;
    }
    if (dynamic_cast<ListTag*>(first) != NULL && compareLists)
    {
        ListTag* firstList = dynamic_cast<ListTag*>(first);
        ListTag* secondList = dynamic_cast<ListTag*>(second);
        if (firstList->size() == 0)
            return secondList->size() == 0;
        for (int i = 0; i < firstList->size(); ++i)
        {
            Tag* element = firstList->get(i);
            bool found = false;
            for (int j = 0; j < secondList->size(); ++j)
            {
                if (compareNbt(element, secondList->get(j), compareLists))
                {
                    found = true;
                    break;
                }
            }
            if (!found)
                return false;
        }
        return true;
    }
    return first->equals(second);
}

BlockPos NbtUtils::readBlockPos(CompoundTag* tag)
{
    return BlockPos(tag->getInt(L"X"), tag->getInt(L"Y"), tag->getInt(L"Z"));
}

CompoundTag* NbtUtils::writeBlockPos(const BlockPos& pos)
{
    CompoundTag* tag = new CompoundTag();
    tag->putInt(L"X", pos.x);
    tag->putInt(L"Y", pos.y);
    tag->putInt(L"Z", pos.z);
    return tag;
}

void NbtUtils::mapToBlock(std::wstring& name, int& data)
{
    if (name == L"minecraft:stone_bricks")
    {
        name = L"minecraft:stonebrick";
        data = 0;
        return;
    }
    if (name == L"minecraft:bricks")
    {
        name = L"minecraft:brick_block";
        data = 0;
        return;
    }
    if (name == L"minecraft:chiseled_stone_bricks")
    {
        name = L"minecraft:stonebrick";
        data |= StoneBrickBlock::Variant::CHISELED->getData();
        return;
    }
    if (name == L"minecraft:cracked_stone_bricks")
    {
        name = L"minecraft:stonebrick";
        data |= StoneBrickBlock::Variant::CRACKED->getData();
        return;
    }
    if (name == L"minecraft:mossy_stone_bricks")
    {
        name = L"minecraft:stonebrick";
        data |= StoneBrickBlock::Variant::MOSSY->getData();
        return;
    }
    if (name == L"minecraft:polished_granite")
    {
        name = L"minecraft:stone";
        data |= StoneBlock::Variant::SMOOTH_GRANITE->getData();
        return;
    }
    if (name == L"minecraft:diorite")
    {
        name = L"minecraft:stone";
        data |= StoneBlock::Variant::DIORITE->getData();
        return;
    }
    if (name == L"minecraft:polished_diorite")
    {
        name = L"minecraft:stone";
        data |= StoneBlock::Variant::SMOOTH_DIORITE->getData();
        return;
    }
    if (name == L"minecraft:dark_oak_planks")
    {
        name = L"minecraft:planks";
        data |= PlanksBlock::Variant::DARK_OAK->getData();
        return;
    }
    if (name == L"minecraft:spruce_planks")
    {
        name = L"minecraft:planks";
        data |= PlanksBlock::Variant::SPRUCE->getData();
        return;
    }
    if (name == L"minecraft:cut_sandstone")
    {
        name = L"minecraft:sandstone";
        data |= SandStoneBlock::SMOOTH->getData();
        return;
    }
    if (name == L"minecraft:light_blue_terracotta")
    {
        name = L"minecraft:stained_hardened_clay";
        data |= 3;
        return;
    }
    if (name == L"minecraft:magma_block")
    {
        name = L"minecraft:magma";
        return;
    }
    if (name == L"minecraft:stripped_oak_log")
    {
        name = L"minecraft:stripped_log_oak";
        return;
    }
    if (name == L"minecraft:stripped_spruce_log")
    {
        name = L"minecraft:stripped_log_spruce";
        return;
    }
    if (name == L"minecraft:stripped_birch_log")
    {
        name = L"minecraft:stripped_log_birch";
        return;
    }
    if (name == L"minecraft:stripped_jungle_log")
    {
        name = L"minecraft:stripped_log_jungle";
        return;
    }
    if (name == L"minecraft:stripped_acacia_log")
    {
        name = L"minecraft:stripped_log_acacia";
        return;
    }
    if (name == L"minecraft:stripped_dark_oak_log")
    {
        name = L"minecraft:stripped_log_dark_oak";
        return;
    }
    if (name == L"minecraft:chiseled_sandstone")
    {
        name = L"minecraft:sandstone";
        data |= SandStoneBlock::CHISELED->getData();
        return;
    }
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        mapToBlock114(name, data);
#endif
}

#ifdef MINECRAFT_PC
struct BlockNameMapping
{
    const wchar_t* from;
    const wchar_t* to;
    int data;
};

static const BlockNameMapping BLOCK_NAMES_114[] = {
    {L"minecraft:oak_wood", L"minecraft:wood", 0},
    {L"minecraft:spruce_wood", L"minecraft:wood", 1},
    {L"minecraft:birch_wood", L"minecraft:wood", 2},
    {L"minecraft:acacia_wood", L"minecraft:wood", 4},
    {L"minecraft:dark_oak_wood", L"minecraft:wood", 5},
    {L"minecraft:stripped_oak_wood", L"minecraft:wood", 8},
    {L"minecraft:stripped_spruce_wood", L"minecraft:wood", 9},
    {L"minecraft:stripped_birch_wood", L"minecraft:wood", 10},
    {L"minecraft:stripped_acacia_wood", L"minecraft:wood", 12},
    {L"minecraft:stripped_dark_oak_wood", L"minecraft:wood", 13},
    {L"minecraft:purpur_slab", L"minecraft:stone_slab_4", 0},
    {L"minecraft:dark_oak_log", L"minecraft:log2", 5},
    {L"minecraft:birch_planks", L"minecraft:planks", 2},
    {L"minecraft:illager_captain_wall_banner", L"minecraft:wall_banner", 0},
    {L"minecraft:dark_oak_slab", L"minecraft:wooden_slab", 5},
    {L"minecraft:cobblestone_slab", L"minecraft:stone_slab", 3},
    {L"minecraft:mossy_cobblestone_slab", L"minecraft:stone_slab_2", 3},
    {L"minecraft:mossy_cobblestone_wall", L"minecraft:cobblestone_wall", 1},
    {L"minecraft:white_wool", L"minecraft:wool", 0},
    {L"air", L"minecraft:air", 0},
    {L"minecraft:oak_fence", L"minecraft:fence", 0},
    {L"minecraft:grass_block", L"minecraft:grass", 0},
    {L"minecraft:yellow_wool", L"minecraft:wool", 4},
    {L"minecraft:oak_planks", L"minecraft:planks", 0},
    {L"minecraft:oak_slab", L"minecraft:wooden_slab", 0},
    {L"minecraft:oak_leaves", L"minecraft:leaves", 0},
    {L"minecraft:oak_log", L"minecraft:log", 0},
    {L"minecraft:dandelion", L"minecraft:yellow_flower", 0},
    {L"minecraft:wall_torch", L"minecraft:torch", 0},
    {L"minecraft:acacia_log", L"minecraft:log2", 4},
    {L"minecraft:brown_wall_banner", L"minecraft:wall_banner", 0},
    {L"minecraft:acacia_slab", L"minecraft:wooden_slab", 4},
    {L"minecraft:tall_grass", L"minecraft:tallgrass", 1},
    {L"minecraft:yellow_terracotta", L"minecraft:stained_hardened_clay", 4},
    {L"minecraft:orange_terracotta", L"minecraft:stained_hardened_clay", 1},
    {L"minecraft:spruce_log", L"minecraft:log", 1},
    {L"minecraft:terracotta", L"minecraft:hardened_clay", 0},
    {L"minecraft:potted_cactus", L"minecraft:flower_pot", 0},
    {L"minecraft:sandstone_wall", L"minecraft:cobblestone_wall", 8},
    {L"minecraft:potted_dead_bush", L"minecraft:flower_pot", 0},
    {L"minecraft:white_bed", L"minecraft:bed", 0},
    {L"minecraft:oak_door", L"minecraft:wooden_door", 0},
    {L"minecraft:white_terracotta", L"minecraft:stained_hardened_clay", 0},
    {L"minecraft:yellow_bed", L"minecraft:bed", 0},
    {L"minecraft:oak_pressure_plate", L"minecraft:wooden_pressure_plate", 0},
    {L"minecraft:green_carpet", L"minecraft:carpet", 13},
    {L"minecraft:oak_trapdoor", L"minecraft:trapdoor", 0},
    {L"minecraft:poppy", L"minecraft:red_flower", 0},
    {L"minecraft:smooth_stone_slab", L"minecraft:stone_slab", 0},
    {L"minecraft:potted_dandelion", L"minecraft:flower_pot", 0},
    {L"minecraft:yellow_carpet", L"minecraft:carpet", 4},
    {L"minecraft:smooth_stone", L"minecraft:smoothstone", 0},
    {L"minecraft:blast_furnace", L"minecraft:blastfurnace", 0},
    {L"minecraft:white_carpet", L"minecraft:carpet", 0},
    {L"minecraft:stonecutter", L"minecraft:stonecutter2", 0},
    {L"minecraft:yellow_stained_glass_pane", L"minecraft:stained_glass_pane", 4},
    {L"minecraft:white_stained_glass_pane", L"minecraft:stained_glass_pane", 0},
    {L"minecraft:oak_fence_gate", L"minecraft:fence_gate", 0},
    {L"minecraft:oxeye_daisy", L"minecraft:red_flower", 8},
    {L"minecraft:acacia_planks", L"minecraft:planks", 4},
    {L"minecraft:orange_bed", L"minecraft:bed", 0},
    {L"minecraft:red_terracotta", L"minecraft:stained_hardened_clay", 14},
    {L"minecraft:red_bed", L"minecraft:bed", 0},
    {L"minecraft:acacia_sapling", L"minecraft:sapling", 4},
    {L"minecraft:orange_carpet", L"minecraft:carpet", 1},
    {L"minecraft:orange_stained_glass_pane", L"minecraft:stained_glass_pane", 1},
    {L"minecraft:red_carpet", L"minecraft:carpet", 14},
    {L"minecraft:melon", L"minecraft:melon_block", 0},
    {L"minecraft:attached_melon_stem", L"minecraft:melon_stem", 0},
    {L"minecraft:snow_block", L"minecraft:snow", 0},
    {L"minecraft:blue_bed", L"minecraft:bed", 0},
    {L"minecraft:spruce_slab", L"minecraft:wooden_slab", 1},
    {L"minecraft:blue_carpet", L"minecraft:carpet", 11},
    {L"minecraft:diorite_wall", L"minecraft:cobblestone_wall", 6},
    {L"minecraft:diorite_slab", L"minecraft:stone_slab_3", 4},
    {L"minecraft:spruce_wall_sign", L"minecraft:wall_sign_spruce", 0},
    {L"minecraft:purple_bed", L"minecraft:bed", 0},
    {L"minecraft:fern", L"minecraft:tallgrass", 2},
    {L"minecraft:cobblestone_wall", L"minecraft:cobblestone_wall", 0},
    {L"minecraft:large_fern", L"minecraft:double_plant", 3},
    {L"minecraft:purple_carpet", L"minecraft:carpet", 10},
    {L"minecraft:potted_spruce_sapling", L"minecraft:flower_pot", 0},
    {L"minecraft:potted_poppy", L"minecraft:flower_pot", 0},
    {L"minecraft:cyan_bed", L"minecraft:bed", 0},
    {L"minecraft:green_bed", L"minecraft:bed", 0},
    {L"minecraft:lime_bed", L"minecraft:bed", 0},
    {L"minecraft:granite", L"minecraft:stone", 1},
    {L"minecraft:granite_wall", L"minecraft:cobblestone_wall", 7},
    {L"minecraft:lime_carpet", L"minecraft:carpet", 5},
    {L"minecraft:lime_terracotta", L"minecraft:stained_hardened_clay", 5},
    {L"minecraft:grass", L"minecraft:tallgrass", 1},
    {L"minecraft:light_blue_terracotta", L"minecraft:stained_hardened_clay", 3},
    {L"minecraft:magma_block", L"minecraft:magma", 0},
    {L"minecraft:spruce_planks", L"minecraft:planks", 1},
    {L"minecraft:dark_oak_planks", L"minecraft:planks", 5},
};

void NbtUtils::mapToBlock114(std::wstring& name, int& data)
{
    if (name == L"minecraft:smooth_sandstone")
    {
        name = L"minecraft:sandstone";
        data |= SandStoneBlock::SMOOTH114->getData();
        return;
    }
    if (name == L"minecraft:smooth_sandstone_slab" || name == L"minecraft:sandstone_slab")
    {
        name = L"minecraft:stone_slab_2";
        data |= PrismarineSlabBlock::Variant::SMOOTH_SANDSTONE->getData();
        return;
    }
    if (name == L"minecraft:cut_sandstone")
    {
        name = L"minecraft:sandstone";
        data |= SandStoneBlock::SMOOTH->getData();
        return;
    }
    for (size_t i = 0; i < sizeof(BLOCK_NAMES_114) / sizeof(BLOCK_NAMES_114[0]); ++i)
    {
        if (name == BLOCK_NAMES_114[i].from)
        {
            name = BLOCK_NAMES_114[i].to;
            data |= BLOCK_NAMES_114[i].data;
            return;
        }
    }
}

static const BlockState* ApplyTemplateProperty(const std::wstring& key, const std::wstring& value,
                                               const BlockState* state)
{
    Block* block = state->getBlock();
    if (key == L"type")
    {
        if (value == L"top" || value == L"bottom")
        {
            std::vector<const Property*> properties = block->getBlockStateDefinition()->getProperties();
            for (size_t i = 0; i < properties.size(); ++i)
            {
                if (properties[i] == HalfSlabBlock::TYPE)
                    return block->setPropertyValueFromString(state, HalfSlabBlock::TYPE, value);
            }
            return state;
        }
        if (value == L"double")
        {
            int data = block->convertBlockStateToLegacyData(state);
            if (block == Blocks::stone_slab)
                return Blocks::double_stone_slab->getBlockState(data);
            if (block == Blocks::wooden_slab)
                return Blocks::double_wooden_slab->getBlockState(data);
            if (block == Blocks::stone_slab2)
                return Blocks::double_stone_slab2->getBlockState(data);
            if (block == Blocks::purpur_slab)
                return Blocks::purpur_double_slab->getBlockState(data);
            if (block == Blocks::prismarine_slab)
                return Blocks::prismarine_double_slab->getBlockState(data);
        }
        return state;
    }
    if (block == Blocks::bell && key == L"attachment")
    {
        const wchar_t* number = NULL;
        if (value == L"floor")
            number = L"0";
        else if (value == L"ceiling")
            number = L"1";
        else if (value == L"single_wall")
            number = L"2";
        else if (value == L"double_wall")
            number = L"3";
        if (number != NULL)
            return block->setPropertyValueFromString(state, BellBlock::ATTACHMENT, number);
    }
    return state;
}
#endif

const BlockState* NbtUtils::readBlockState(CompoundTag* tag)
{
    if (!tag->contains(L"Name", Tag::TAG_STRING))
        return Blocks::air->defaultBlockState();
    std::wstring name = tag->getString(L"Name");
    int data = 0;
    mapToBlock(name, data);
    Block* block = Block::byString(name);
    const BlockState* state = block->defaultBlockState();
    if (tag->contains(L"Properties", Tag::TAG_COMPOUND))
    {
        CompoundTag* properties = tag->getCompound(L"Properties");
        BlockStateDefinition* definition = block->getBlockStateDefinition();
        std::vector<std::wstring>* keys = properties->getAllKeys();
        std::vector<const Property*> blockProperties = definition->getProperties();
        for (std::vector<std::wstring>::iterator it = keys->begin(); it != keys->end(); ++it)
        {
            std::wstring key = *it;
            for (std::vector<const Property*>::iterator property = blockProperties.begin();
                 property != blockProperties.end(); ++property)
            {
                const Property* blockProperty = *property;
                if (key == blockProperty->getName())
                {
                    state = block->setPropertyValueFromString(state, blockProperty, properties->getString(key));
                }
            }
#ifdef MINECRAFT_PC
            if (PcUpdate114Enabled())
            {
                state = ApplyTemplateProperty(key, properties->getString(key), state);
                block = state->getBlock();
            }
#endif
        }
        delete keys;
    }
    return block->getBlockState(block->convertBlockStateToLegacyData(state) | data);
}
