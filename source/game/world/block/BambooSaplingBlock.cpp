#include "game/world/block/BambooSaplingBlock.hpp"

#include "game/core/IconRegister.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BambooBlock.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/GrassBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/MyceliumBlock.hpp"
#include "game/world/block/SandBlock.hpp"
#include "game/world/generation/Player.hpp"

BambooSaplingBlock::BambooSaplingBlock() : SaplingBlock(), mIcon(NULL)
{
}

EBlockRenderShape BambooSaplingBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_BAMBOO_SAPLING;
}

void BambooSaplingBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random)
{
    if (level->mIsClientSide)
        return;
    Bush::tick(level, pos, state, random);
    if (level->getBlock(pos) != this)
        return;
    if (random->nextInt(3) == 0 && level->isEmptyBlock(pos.above()) && level->getRawBrightness(pos.above()) >= 9)
        growBamboo(level, pos);
    Bush::tick(level, pos, state, random);
}

void BambooSaplingBlock::growBamboo(Level* level, const BlockPos& pos)
{
    const BlockState* stalk = Blocks::bamboo->defaultBlockState()->setValue(BambooBlock::THICKNESS, 0);
    level->setBlock(pos, stalk, Block::UPDATE_ALL, false);
    level->setBlock(pos.above(), stalk->setValue(BambooBlock::LEAF_SIZE, 1), Block::UPDATE_ALL, false);
}

Item* BambooSaplingBlock::getResource(const BlockState*, Random*, int)
{
    return Items::bamboo;
}

bool BambooSaplingBlock::mayPlace(Level* level, const BlockPos& pos)
{
    return Block::mayPlace(level, pos) && canSurvive(level, pos, NULL);
}

bool BambooSaplingBlock::canSurvive(Level* level, const BlockPos& pos, const BlockState*)
{
    Material* material = level->getLiquidBlock(pos)->mMaterial;
    if (material == Material::WATER || material == Material::LAVA)
        return false;
    Block* below = level->getBlockState(pos.below())->getBlock();
    return below == Blocks::grass || below == Blocks::dirt || below == Blocks::sand || below == Blocks::mycelium
           || below == Blocks::gravel;
}

void BambooSaplingBlock::playerDestroy(Level* level, boost::shared_ptr<Player>, const BlockPos& pos, const BlockState*,
                                       boost::shared_ptr<BlockEntity>, not_null_ptr<ItemInstance>)
{
    popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::bamboo), 1)));
}

not_null_ptr<ItemInstance> BambooSaplingBlock::getSilkTouchItemInstance(const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::bamboo)));
}

int BambooSaplingBlock::getDescriptionId(int data)
{
    return Block::getDescriptionId(data);
}

not_null_ptr<ItemInstance> BambooSaplingBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Items::bamboo));
}

void BambooSaplingBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"bamboo_sapling");
}

TextureAtlasSprite* BambooSaplingBlock::getTexture(const Direction*, const BlockState*)
{
    return mIcon;
}

bool BambooSaplingBlock::isValidBonemealTarget(Level* level, const BlockPos& pos, const BlockState*, bool)
{
    return level->isEmptyBlock(pos.above());
}

bool BambooSaplingBlock::isBonemealSuccess(Level* level, Random*, const BlockPos& pos, const BlockState*)
{
    return level->isEmptyBlock(pos.above());
}

void BambooSaplingBlock::performBonemeal(Level* level, Random*, const BlockPos& pos, const BlockState*)
{
    if (level->isEmptyBlock(pos.above()))
        growBamboo(level, pos);
}
