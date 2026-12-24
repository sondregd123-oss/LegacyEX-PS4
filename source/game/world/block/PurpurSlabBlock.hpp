#ifndef GAME_WORLD_BLOCK_PURPURSLABBLOCK_HPP
#define GAME_WORLD_BLOCK_PURPURSLABBLOCK_HPP

#include <string>

#include "game/core/StringRepresentable.hpp"
#include "game/world/block/HalfSlabBlock.hpp"

class BlockPos;
class BlockState;
class BlockStateDefinition;
class Boxed;
class Direction;
class Level;
class Random;
class Property;
class ItemInstance;
class TextureAtlasSprite;

template <class T> class EnumProperty;

class PurpurSlabBlock : public HalfSlabBlock
{
public:
    class Variant : public StringRepresentable
    {
    public:
        static Variant* DEFAULT;

        Variant(std::wstring name);
        virtual std::wstring toString() const;
        virtual std::wstring getSerializedName() const;

        std::wstring mName;
#ifdef MINECRAFT_PC
        static Variant* MOSSY_STONE_BRICKS;
        static Variant* SMOOTH_QUARTZ;
        static Variant* STONE;
        static Variant* CUT_SANDSTONE;
        static Variant* CUT_RED_SANDSTONE;
        static Variant* END_STONE_BRICK;

        Variant(int data, const std::wstring& name, int nameId);
        static Variant* byData(int data);
        int getData();
        int getNameId();

        int mData;
        int mNameId;
#endif
    };

    static EnumProperty<Variant*>* VARIANT;

    PurpurSlabBlock();
    virtual const BlockState* getBlockState(int data);
    virtual int convertBlockStateToLegacyData(const BlockState* state);
    virtual ~PurpurSlabBlock() {}
    virtual void DerivedInit();
    virtual Item* getResource(const BlockState* state, Random* random, int lootBonus);
    virtual not_null_ptr<ItemInstance> getCloneItemInstance(Level* level, const BlockPos& pos, const BlockState* state);
    virtual BlockStateDefinition* createBlockStateDefinition();
    virtual int getAuxName(int auxValue);
    virtual Property* getTypeProperty();
    virtual Boxed* getTypeForItem(not_null_ptr<ItemInstance> itemInstance);
    static void blockStaticCtor();
#ifdef MINECRAFT_PC
    virtual int getSpawnResourcesAuxValue(const BlockState* state);
    virtual TextureAtlasSprite* getTexture(const Direction* direction, const BlockState* state);
#endif
};

#endif
