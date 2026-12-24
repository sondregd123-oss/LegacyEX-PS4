#include "game/world/block/SweetBerryBushBlock.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/Direction.hpp"
#include "game/core/DyeColor.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/IconRegister.hpp"
#include "game/item/ItemId.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/IntegerProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/generation/Player.hpp"

AbstractProperty<int>* SweetBerryBushBlock::AGE = static_cast<AbstractProperty<int>*>(
    IntegerProperty::create(L"age", 0, 3));

static const AABB* SAPLING_SHAPE = AABB::newPermanent(0.3, 0.0, 0.3, 0.7, 0.5, 0.7);
static const AABB* MID_GROWTH_SHAPE = AABB::newPermanent(0.1, 0.0, 0.1, 0.9, 1.0, 0.9);

SweetBerryBushBlock::SweetBerryBushBlock() : Bush()
{
    for (int i = 0; i < 4; i++)
        mAgeIcons[i] = NULL;
    DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue(AGE, 0));
}

BlockStateDefinition* SweetBerryBushBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {AGE};
    return new BlockStateDefinition(this, properties, 1);
}

const BlockState* SweetBerryBushBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(AGE, data);
}

int SweetBerryBushBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(AGE);
}

void SweetBerryBushBlock::registerIcons(IconRegister* iconRegister)
{
    mAgeIcons[0] = iconRegister->registerIcon(L"berry_bush_sapling");
    mAgeIcons[1] = iconRegister->registerIcon(L"berry_bush_no_berries");
    mAgeIcons[2] = iconRegister->registerIcon(L"berry_bush_some_berries");
    mAgeIcons[3] = iconRegister->registerIcon(L"berry_bush_full_berries");
}

TextureAtlasSprite* SweetBerryBushBlock::getTexture(const Direction*, const BlockState* state)
{
    return mAgeIcons[state->getValue(AGE)];
}

const AABB* SweetBerryBushBlock::getShape(const BlockState* state, LevelSource* levelSource, const BlockPos& pos)
{
    if (!state->hasProperty(AGE))
        return Bush::getShape(state, levelSource, pos);
    return state->getValue(AGE) > 0 ? MID_GROWTH_SHAPE : SAPLING_SHAPE;
}

void SweetBerryBushBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random* random)
{
    if (level->mIsClientSide)
        return;
    Bush::tick(level, pos, state, random);
    if (level->getBlockState(pos)->getBlock() != this || random->nextInt(5) != 0)
        return;
    const BlockState* current = level->getBlockState(pos);
    int age = current->getValue(AGE);
    level->setBlock(pos, current->setValue(AGE, age < 3 ? age + 1 : age), Block::UPDATE_ALL, false);
}

int SweetBerryBushBlock::getBerryCount(const BlockState* state, Random* random, int lootBonus)
{
    int age = state->getValue(AGE);
    if (age > 3)
        age = 3;
    if (age < 2)
        return 1;
    int count = age - 1;
    if (count > 2)
        count = 2;
    if (count < 0)
        count = 0;
    return count + (random->nextInt(lootBonus + 2) > 0 ? 1 : 0);
}

void SweetBerryBushBlock::spawnResources(Level* level, const BlockPos& pos, const BlockState* state, int lootBonus)
{
    if (level->mIsClientSide)
        return;
    int count = getBerryCount(state, level->mRandom, lootBonus);
    for (int i = 0; i < count; i++)
        popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Items::sweetBerries)));
}

bool SweetBerryBushBlock::use(Level* level, const BlockPos& pos, const BlockState* state,
                              boost::shared_ptr<Player> player, InteractionHand::EInteractionHand hand,
                              const Direction* direction, float hitX, float hitY, float hitZ, bool clientSide)
{
    if (level->mIsClientSide)
        return true;
    not_null_ptr<ItemInstance> held = player->getItemInHand(hand);
    if (DyeColor::byItemData(held->getAuxValue()) == DyeColor::WHITE && held->getAuxValue() < 16)
        return false;

    int count = getBerryCount(level->getBlockState(pos), level->mRandom, 0);
    if (count < 2)
        return false;
    level->setBlock(pos, level->getBlockState(pos)->setValue(AGE, 1), Block::UPDATE_ALL, false);
    not_null_ptr<ItemInstance> berries(new ItemInstance(Items::sweetBerries, count));
    if (!player->mInventory->add(berries))
        player->drop(berries, false);
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::SWEET_BERRY_BUSH_PICK,
                     SoundSource::eSoundSource_Blocks, 1.0f, 1.0f, 16.0f);
    return true;
}

void SweetBerryBushBlock::attack(Level* level, const BlockPos& pos, boost::shared_ptr<Player> player)
{
    if (level->getBlockState(pos)->getValue(AGE) < 1)
        level->destroyBlock(pos, true);
    Block::attack(level, pos, player);
}

void SweetBerryBushBlock::entityInside(Level* level, const BlockPos& pos, const BlockState* state,
                                       const boost::shared_ptr<Entity>& entity)
{
    const BlockState* current = level->getBlockState(pos);
    if (current->getBlock() != Blocks::sweet_berry_bush || current->getValue(AGE) <= 0)
        return;
    entity->makeStuckInWeb(0.75f);
    if (entity->GetType() == EntityType::ITEM_ENTITY || entity->GetType() == EntityType::BOAT)
        return;
    if (fabs(entity->mX - entity->mXo) > 0.003 || fabs(entity->mZ - entity->mZo) > 0.003)
        entity->hurt(DamageSource::GENERIC, 1.0f);
}

bool SweetBerryBushBlock::isPathfindable(LevelSource* levelSource, const BlockPos& pos)
{
    const BlockState* state = levelSource->getBlockState(pos);
    if (state->getBlock() != Blocks::sweet_berry_bush)
        return true;
    return state->getValue(AGE) == 0;
}

bool SweetBerryBushBlock::mayPlace(Level* level, const BlockPos& pos)
{
    Material* material = level->getLiquidBlockState(pos.below())->getMaterial();
    if (material == Material::AIR || material == Material::LAVA)
        return false;
    return Bush::mayPlace(level, pos);
}

bool SweetBerryBushBlock::canContainLiquid(const BlockState*) const
{
    return false;
}

bool SweetBerryBushBlock::isSilkTouchable()
{
    return false;
}

not_null_ptr<ItemInstance> SweetBerryBushBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Items::sweetBerries));
}

unsigned int SweetBerryBushBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if (tooltipData.m_eInteractionResult != InteractionResult::eInteractionResult_Fail)
    {
        int age = tooltipData.m_pBlockState->getValue(AGE);
        if (Item::getId(tooltipData.m_pItemInstance->getItem()) == ItemId::DYE
            && tooltipData.m_pItemInstance->getAuxValue() == 15)
        {
            if (age < 3)
                return IDS_TOOLTIPS_GROW;
        }
        else if (age > 1)
        {
            return IDS_TOOLTIPS_HARVEST;
        }
    }
    return Block::GetInteractTooltip(tooltipData);
}

bool SweetBerryBushBlock::isValidBonemealTarget(Level* level, const BlockPos& pos, const BlockState* state, bool)
{
    return isBonemealSuccess(level, level->mRandom, pos, state);
}

bool SweetBerryBushBlock::isBonemealSuccess(Level* level, Random*, const BlockPos& pos, const BlockState*)
{
    return level->getBlockState(pos)->getValue(AGE) < 3;
}

void SweetBerryBushBlock::performBonemeal(Level* level, Random*, const BlockPos& pos, const BlockState*)
{
    const BlockState* state = level->getBlockState(pos);
    int age = state->getValue(AGE);
    if (age > 2)
        return;
    level->setBlock(pos, state->setValue(AGE, age + 1), Block::UPDATE_ALL, false);
}
