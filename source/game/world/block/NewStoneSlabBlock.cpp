#include "game/world/block/NewStoneSlabBlock.hpp"
#include "game/core/StringIds.hpp"

#include <typeinfo>
#include <boost/unordered_set.hpp>

#include "game/core/IconRegister.hpp"
#include "game/core/L10N.hpp"
#include "game/core/Direction.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/EnumProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/MaterialColor.hpp"
#include "game/world/block/Predicates.hpp"
#include "game/world/block/RedSandStoneBlock.hpp"
#include "game/world/block/SandBlock.hpp"
#include "game/world/block/StoneBlock.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "platform/pc/PcUpdate114.hpp"

EnumProperty<NewStoneSlabBlock::Variant*>* NewStoneSlabBlock::VARIANT = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::RED_SANDSTONE = NULL;
static Property* gNewStoneSlabSeamlessProperty = BooleanProperty::create(L"seamless");
static NewStoneSlabBlock::Variant* gDefaultVariant;
#ifdef MINECRAFT_PC
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::SMOOTH_RED_SANDSTONE = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::POLISHED_ANDESITE = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::ANDESITE = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::DIORITE = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::POLISHED_DIORITE = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::GRANITE = NULL;
NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::POLISHED_GRANITE = NULL;
static NewStoneSlabBlock::Variant* gNewStoneSlabVariants[8];
#endif

NewStoneSlabBlock::Variant::Variant(int data, const std::wstring& name, int translationKey,
                                    const MaterialColor* materialColor)
    : mData(data),
      mMaterialColor(materialColor)
{
    mName = name;
    mTranslationKey = translationKey;
}

NewStoneSlabBlock::Variant* NewStoneSlabBlock::Variant::byData(int data)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        if (static_cast<unsigned int>(data) >= 8)
        {
            data = 0;
        }
        return gNewStoneSlabVariants[data];
    }
#endif
    return gDefaultVariant;
}

int NewStoneSlabBlock::Variant::getData()
{
    return mData;
}

const MaterialColor* NewStoneSlabBlock::Variant::getMaterialColor()
{
    return mMaterialColor;
}

int NewStoneSlabBlock::Variant::getTranslationKey()
{
    return mTranslationKey;
}

std::wstring NewStoneSlabBlock::Variant::toString() const
{
    return mName;
}

std::wstring NewStoneSlabBlock::Variant::getSerializedName() const
{
    return mName;
}

NewStoneSlabBlock::NewStoneSlabBlock() : HalfSlabBlock(Material::STONE)
{
}

void NewStoneSlabBlock::DerivedInit()
{
    HalfSlabBlock::DerivedInit();

    const BlockState* state = mStateDefinition->any();
    bool fullSize = isFullSize();
    if (fullSize)
    {
        state = state->setValue(static_cast<const AbstractProperty<bool>*>(gNewStoneSlabSeamlessProperty), false);
    }
    else
    {
        state = state->setValue(TYPE, BOTTOM);
    }

    registerDefaultState(state->setValue(VARIANT, gDefaultVariant));
}

void NewStoneSlabBlock::blockStaticCtor()
{
    gDefaultVariant = new Variant(0, L"red_sandstone", IDS_TILE_STONESLAB_REDSANDSTONE,
                                  SandBlock::Variant::RED_SAND->getMaterialColor());
    Variant::RED_SANDSTONE = gDefaultVariant;

    std::wstring propertyName(L"variant");
    boost::unordered_set<Variant*> values;
    values.insert(Variant::RED_SANDSTONE);
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        const MaterialColor* redSand = SandBlock::Variant::RED_SAND->getMaterialColor();
        Variant::SMOOTH_RED_SANDSTONE = new Variant(1, L"smooth_red_sandstone_slab",
                                                    IDS_TILE_SLAB_RED_SANDSTONE_SMOOTH, redSand);
        Variant::POLISHED_ANDESITE = new Variant(2, L"polished_andesite_slab", IDS_TILE_SLAB_ANDESITE_SMOOTH,
                                                 StoneBlock::Variant::SMOOTH_ANDESITE->getMaterialColor());
        Variant::ANDESITE = new Variant(3, L"andesite_slab", IDS_TILE_SLAB_ANDESITE,
                                        StoneBlock::Variant::ANDESITE->getMaterialColor());
        Variant::DIORITE = new Variant(4, L"diorite_slab", IDS_TILE_SLAB_DIORITE,
                                       StoneBlock::Variant::DIORITE->getMaterialColor());
        Variant::POLISHED_DIORITE = new Variant(5, L"polished_diorite_slab", IDS_TILE_SLAB_DIORITE_SMOOTH,
                                                StoneBlock::Variant::SMOOTH_DIORITE->getMaterialColor());
        Variant::GRANITE = new Variant(6, L"granite_slab", IDS_TILE_SLAB_GRANITE,
                                       StoneBlock::Variant::GRANITE->getMaterialColor());
        Variant::POLISHED_GRANITE = new Variant(7, L"polished_granite_slab", IDS_TILE_SLAB_GRANITE_SMOOTH,
                                                StoneBlock::Variant::SMOOTH_GRANITE->getMaterialColor());
        gNewStoneSlabVariants[0] = Variant::RED_SANDSTONE;
        gNewStoneSlabVariants[1] = Variant::SMOOTH_RED_SANDSTONE;
        gNewStoneSlabVariants[2] = Variant::POLISHED_ANDESITE;
        gNewStoneSlabVariants[3] = Variant::ANDESITE;
        gNewStoneSlabVariants[4] = Variant::DIORITE;
        gNewStoneSlabVariants[5] = Variant::POLISHED_DIORITE;
        gNewStoneSlabVariants[6] = Variant::GRANITE;
        gNewStoneSlabVariants[7] = Variant::POLISHED_GRANITE;
        for (int i = 1; i < 8; i++)
        {
            values.insert(gNewStoneSlabVariants[i]);
        }
    }
#endif
    VARIANT = EnumProperty<Variant*>::create(propertyName, typeid(Variant), values, Predicates<Variant*>::alwaysTrue);
}

std::wstring NewStoneSlabBlock::getName()
{
    return L10N::GetString(IDS_TILE_STONESLAB);
}

Item* NewStoneSlabBlock::getResource(const BlockState* state, Random* random, int lootBonus)
{
    return Item::byBlock(Blocks::stone_slab2);
}

not_null_ptr<ItemInstance> NewStoneSlabBlock::getCloneItemInstance(Level* level, const BlockPos& pos,
                                                                   const BlockState* state)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        return not_null_ptr<ItemInstance>(
            new ItemInstance(Item::byBlock(Blocks::stone_slab2), 1, state->getValue(VARIANT)->getData()));
    }
#endif
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::stone_slab2)));
}

int NewStoneSlabBlock::getAuxName(int auxValue)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        return Variant::byData(auxValue)->getTranslationKey();
    }
#endif
    return Block::getDescriptionId(auxValue);
}

Property* NewStoneSlabBlock::getTypeProperty()
{
    return VARIANT;
}

Boxed* NewStoneSlabBlock::getTypeForItem(not_null_ptr<ItemInstance> itemInstance)
{
    return new TypedBoxed<Variant*>(Variant::byData(itemInstance->getAuxValue() & 7));
}

const BlockState* NewStoneSlabBlock::getBlockState(int data)
{
    const BlockState* state = defaultBlockState()->setValue(VARIANT, Variant::byData(data & 7));

    if (isFullSize())
    {
        state = state->setValue(static_cast<const AbstractProperty<bool>*>(gNewStoneSlabSeamlessProperty),
                                (data & 8) != 0);
    }
    else
    {
        state = state->setValue(TYPE, (data & 8) == 0 ? BOTTOM : TOP);
    }

    return state;
}

int NewStoneSlabBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    int data = state->getValue(VARIANT)->getData();

    if (isFullSize())
    {
        if (state->getValue(static_cast<const AbstractProperty<bool>*>(gNewStoneSlabSeamlessProperty)))
        {
            data |= 8;
        }
    }
    else if (state->getValue(TYPE) == TOP)
    {
        data |= 8;
    }

    return data;
}

BlockStateDefinition* NewStoneSlabBlock::createBlockStateDefinition()
{
    if (isFullSize())
    {
        static const Property* fullProperties[2] = {gNewStoneSlabSeamlessProperty, VARIANT};
        return new BlockStateDefinition(this, fullProperties, 2);
    }

    static const Property* halfProperties[2] = {TYPE, VARIANT};
    return new BlockStateDefinition(this, halfProperties, 2);
}

const MaterialColor* NewStoneSlabBlock::getMapColor(const BlockState* state, LevelSource* levelSource,
                                                    const BlockPos& pos)
{
    return state->getValue(VARIANT)->getMaterialColor();
}

int NewStoneSlabBlock::getSpawnResourcesAuxValue(const BlockState* state)
{
    return state->getValue(VARIANT)->getData();
}

TextureAtlasSprite* NewStoneSlabBlock::getTexture(const Direction* direction, const BlockState* state)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
    {
        Variant* variant = state->getValue(VARIANT);
        StoneBlock::Variant* stone = NULL;
        if (variant == Variant::SMOOTH_RED_SANDSTONE)
        {
            int data = RedSandStoneBlock::Variant::SMOOTH114->getData();
            return Blocks::red_sandstone->getTexture(direction, Blocks::red_sandstone->getBlockState(data));
        }
        else if (variant == Variant::POLISHED_ANDESITE)
            stone = StoneBlock::Variant::SMOOTH_ANDESITE;
        else if (variant == Variant::ANDESITE)
            stone = StoneBlock::Variant::ANDESITE;
        else if (variant == Variant::DIORITE)
            stone = StoneBlock::Variant::DIORITE;
        else if (variant == Variant::POLISHED_DIORITE)
            stone = StoneBlock::Variant::SMOOTH_DIORITE;
        else if (variant == Variant::GRANITE)
            stone = StoneBlock::Variant::GRANITE;
        else if (variant == Variant::POLISHED_GRANITE)
            stone = StoneBlock::Variant::SMOOTH_GRANITE;
        if (stone != NULL)
        {
            return Blocks::stone->getTexture(direction, Blocks::stone->getBlockState(stone->getData()));
        }
    }
#endif
    if (direction == Direction::UP || direction == Direction::DOWN)
    {
        return mIcon;
    }

    return mSideTexture;
}

void NewStoneSlabBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"red_sandstone_top");
    mSideTexture = iconRegister->registerIcon(L"red_sandstone_normal");
}
