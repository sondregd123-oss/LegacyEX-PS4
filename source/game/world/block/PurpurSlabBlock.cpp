#include "game/world/block/PurpurSlabBlock.hpp"

#include <typeinfo>
#include <boost/unordered_set.hpp>

#include "game/core/Boxed.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/EnumProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/MaterialColor.hpp"
#include "game/world/block/Predicate.hpp"
#include "game/world/block/Predicates.hpp"
#include "game/world/block/QuartzBlock.hpp"
#include "game/world/block/RedSandStoneBlock.hpp"
#include "game/world/block/SandStoneBlock.hpp"
#include "game/world/block/StoneBlock.hpp"
#include "game/world/block/StoneBrickBlock.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "platform/pc/PcUpdate114.hpp"

EnumProperty<PurpurSlabBlock::Variant*>* PurpurSlabBlock::VARIANT = NULL;
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::DEFAULT = new PurpurSlabBlock::Variant(L"default");
#ifdef MINECRAFT_PC
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::MOSSY_STONE_BRICKS = NULL;
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::SMOOTH_QUARTZ = NULL;
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::STONE = NULL;
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::CUT_SANDSTONE = NULL;
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::CUT_RED_SANDSTONE = NULL;
PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::END_STONE_BRICK = NULL;
static PurpurSlabBlock::Variant* gPurpurSlabVariants[7] = {PurpurSlabBlock::Variant::DEFAULT};

static int VariantCount()
{
    if (PcUpdate114Enabled())
        return 7;
    return 1;
}
#else
static PurpurSlabBlock::Variant* gPurpurSlabVariants[1] = {PurpurSlabBlock::Variant::DEFAULT};
#endif

PurpurSlabBlock::Variant::Variant(std::wstring name)
{
    mName = name;
#ifdef MINECRAFT_PC
    mData = 0;
    mNameId = IDS_TILE_PURPUR_SLAB;
#endif
}

#ifdef MINECRAFT_PC
PurpurSlabBlock::Variant::Variant(int data, const std::wstring& name, int nameId)
{
    mName = name;
    mData = data;
    mNameId = nameId;
}

PurpurSlabBlock::Variant* PurpurSlabBlock::Variant::byData(int data)
{
    if (static_cast<unsigned int>(data) >= static_cast<unsigned int>(VariantCount()))
    {
        data = 0;
    }
    return gPurpurSlabVariants[data];
}

int PurpurSlabBlock::Variant::getData()
{
    return mData;
}

int PurpurSlabBlock::Variant::getNameId()
{
    return mNameId;
}
#endif

std::wstring PurpurSlabBlock::Variant::toString() const
{
    return mName;
}

std::wstring PurpurSlabBlock::Variant::getSerializedName() const
{
    return mName;
}

void PurpurSlabBlock::blockStaticCtor()
{
    std::wstring name(L"variant");
    EnumProperty<Variant*>* variant;
    Predicate<Variant*>* filter = Predicates<Variant*>::alwaysTrue;
    {
        boost::unordered_set<Variant*> values;
        values.insert(gPurpurSlabVariants[0]);
#ifdef MINECRAFT_PC
        if (PcUpdate114Enabled())
        {
            Variant::DEFAULT->mName = L"purpur_slab";
            Variant::MOSSY_STONE_BRICKS = new Variant(1, L"mossy_stone_bricks_slab", IDS_TILE_SLAB_MOSSY_STONE_BRICK);
            Variant::SMOOTH_QUARTZ = new Variant(2, L"smooth_quartz_slab", IDS_TILE_SLAB_QUARTZ_SMOOTH);
            Variant::STONE = new Variant(3, L"stone_slab", IDS_TILE_STONESLAB_STONE);
            Variant::CUT_SANDSTONE = new Variant(4, L"cut_sandstone_slab", IDS_TILE_SLAB_SANDSTONE_CUT);
            Variant::CUT_RED_SANDSTONE = new Variant(5, L"cut_red_sandstone_slab", IDS_TILE_SLAB_RED_SANDSTONE_CUT);
            Variant::END_STONE_BRICK = new Variant(6, L"endstone_brick_slab", IDS_TILE_SLAB_END_BRICK);
            gPurpurSlabVariants[1] = Variant::MOSSY_STONE_BRICKS;
            gPurpurSlabVariants[2] = Variant::SMOOTH_QUARTZ;
            gPurpurSlabVariants[3] = Variant::STONE;
            gPurpurSlabVariants[4] = Variant::CUT_SANDSTONE;
            gPurpurSlabVariants[5] = Variant::CUT_RED_SANDSTONE;
            gPurpurSlabVariants[6] = Variant::END_STONE_BRICK;
            for (int i = 1; i < 7; i++)
            {
                values.insert(gPurpurSlabVariants[i]);
            }
        }
#endif
        variant = EnumProperty<Variant*>::create(name, typeid(Variant), values, filter);
    }
    VARIANT = variant;
}

PurpurSlabBlock::PurpurSlabBlock() : HalfSlabBlock(Material::STONE, MaterialColor::COLOR_MAGENTA)
{
}

void PurpurSlabBlock::DerivedInit()
{
    HalfSlabBlock::DerivedInit();
    const BlockState* state = mStateDefinition->any();
    if (!isFullSize())
    {
        state = state->setValue(TYPE, BOTTOM);
    }
    registerDefaultState(state->setValue(VARIANT, Variant::DEFAULT));
}

Item* PurpurSlabBlock::getResource(const BlockState*, Random*, int)
{
    return Item::byBlock(Blocks::purpur_slab);
}

not_null_ptr<ItemInstance> PurpurSlabBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState* state)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        return not_null_ptr<ItemInstance>(
            new ItemInstance(Blocks::purpur_slab, 1, state->getValue(VARIANT)->getData()));
    }
#endif
    return not_null_ptr<ItemInstance>(new ItemInstance(Blocks::purpur_slab));
}

const BlockState* PurpurSlabBlock::getBlockState(int data)
{
    Variant* variant = Variant::DEFAULT;
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        variant = Variant::byData(data & 7);
    }
#endif
    const BlockState* state = defaultBlockState()->setValue(VARIANT, variant);
    if (!isFullSize())
    {
        state = state->setValue(TYPE, (data & 8) == 0 ? BOTTOM : TOP);
    }
    return state;
}

int PurpurSlabBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    int data = 0;
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        data = state->getValue(VARIANT)->getData();
    }
#endif
    if (!isFullSize() && state->getValue(HalfSlabBlock::TYPE) == HalfSlabBlock::TOP)
    {
        data |= 8;
    }
    return data;
}

int PurpurSlabBlock::getAuxName(int auxValue)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        return Variant::byData(auxValue)->getNameId();
    }
#endif
    return getDescriptionId(-1);
}

Property* PurpurSlabBlock::getTypeProperty()
{
    return VARIANT;
}

Boxed* PurpurSlabBlock::getTypeForItem(not_null_ptr<ItemInstance> itemInstance)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        return new TypedBoxed<Variant*>(Variant::byData(itemInstance->getAuxValue() & 7));
    }
#endif
    return new TypedBoxed<Variant*>(Variant::DEFAULT);
}

BlockStateDefinition* PurpurSlabBlock::createBlockStateDefinition()
{
    if (isFullSize())
    {
        static const Property* properties[1] = {VARIANT};
        return new BlockStateDefinition(this, properties, 1);
    }

    static const Property* properties[2] = {HalfSlabBlock::TYPE, VARIANT};
    return new BlockStateDefinition(this, properties, 2);
}

#ifdef MINECRAFT_PC
int PurpurSlabBlock::getSpawnResourcesAuxValue(const BlockState* state)
{
    if (PcUpdate114Enabled())
    {
        return state->getValue(VARIANT)->getData();
    }
    return HalfSlabBlock::getSpawnResourcesAuxValue(state);
}

TextureAtlasSprite* PurpurSlabBlock::getTexture(const Direction* direction, const BlockState* state)
{
    if (!PcUpdate114Enabled())
    {
        return HalfSlabBlock::getTexture(direction, state);
    }

    Variant* variant = state->getValue(VARIANT);
    Block* block = Blocks::purpur_block;
    int data = 0;
    if (variant == Variant::MOSSY_STONE_BRICKS)
    {
        block = Blocks::stonebrick;
        data = StoneBrickBlock::Variant::MOSSY->getData();
    }
    else if (variant == Variant::SMOOTH_QUARTZ)
    {
        block = Blocks::quartz_block;
        data = QuartzBlock::Variant::SMOOTH114->getData();
    }
    else if (variant == Variant::STONE)
    {
        block = Blocks::stone;
        data = StoneBlock::Variant::STONE->getData();
    }
    else if (variant == Variant::CUT_SANDSTONE)
    {
        block = Blocks::sandstone;
        data = SandStoneBlock::SMOOTH->getData();
    }
    else if (variant == Variant::CUT_RED_SANDSTONE)
    {
        block = Blocks::red_sandstone;
        data = RedSandStoneBlock::Variant::SMOOTH->getData();
    }
    else if (variant == Variant::END_STONE_BRICK)
    {
        return Blocks::end_bricks->getTexture(direction);
    }
    return block->getTexture(direction, block->getBlockState(data));
}
#endif
