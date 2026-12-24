#include "game/world/block/CampfireBlock.hpp"
#include "game/world/block/Blocks.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/EnchantmentHelper.hpp"
#include "game/item/Enchantments.hpp"
#include "game/item/FurnaceRecipes.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/CampfireBlockEntity.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/MultiPlayerLevel.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/generation/Player.hpp"

DirectionProperty* CampfireBlock::FACING = NULL;
AbstractProperty<bool>* CampfireBlock::EXTINGUISHED =
    static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"on_fire"));

static const AABB* CAMPFIRE_SHAPE = AABB::newPermanent(0.0, 0.0, 0.0, 1.0, 0.4375, 1.0);

static const wchar_t* const FIRE_TEXTURE = L"campfire";
static const wchar_t* const LOG_TEXTURE = L"campfire_log";
static const wchar_t* const LIT_LOG_TEXTURE = L"campfire_log_lit";

static float randomPitch(Random* random)
{
    float a = random->nextFloat();
    float b = random->nextFloat();
    return (a - b) * 0.2f + 1.0f;
}

CampfireBlock::CampfireBlock() : BaseEntityBlock(Material::DECORATION)
{
    mFireIcon = NULL;
    mLogIcon = NULL;
    mLitLogIcon = NULL;
    FACING = HorizontalDirectionalBlock::FACING;
    Block::DerivedInit();
    mFullBlock = false;
    setTicking(true);
    registerDefaultState(mStateDefinition->any()
                             ->setValue(FACING, Direction::SOUTH)
                             ->setValue<bool>(EXTINGUISHED, false));
}

bool CampfireBlock::canProvideSupport(const BlockState*, const Direction*, EBlockSupportType)
{
    return false;
}

int CampfireBlock::getLightEmission(const BlockState* state)
{
    if (state->getBlock() != Blocks::campfire || state->getValue(EXTINGUISHED))
        return 0;
    return 15;
}

unsigned int CampfireBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((!tooltipData.m_bUseBlock && !tooltipData.m_bUseItemOnBlock) || !tooltipData.m_bCanPlace)
        return Block::GetInteractTooltip(tooltipData);

    not_null_ptr<ItemInstance> item = tooltipData.m_pItemInstance;
    bool extinguished = tooltipData.m_pBlockState->getValue(EXTINGUISHED);
    ItemInstance* result = FurnaceRecipes::getInstance()->getResult(item, FurnaceRecipes::COOKER_CAMPFIRE);
    if (!item->isEmpty() && !result->isEmpty())
    {
        boost::shared_ptr<CampfireBlockEntity> campfire = getCampfire(tooltipData.m_pLevel, tooltipData.m_blockPos);
        if (campfire != NULL && campfire->hasEmptySlot())
            return IDS_TOOLTIPS_COOK;
    }
    if (isShovel(item) && !extinguished)
        return IDS_TOOLTIPS_DOUSE;
    if (isIgniter(tooltipData.m_pPlayer, item) && extinguished)
        return IDS_TOOLTIPS_IGNITE;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* CampfireBlock::getBlockState(int data)
{
    return defaultBlockState()
        ->setValue(FACING, Direction::from2DDataValue(data))
        ->setValue<bool>(EXTINGUISHED, (data >> 2 & 1) != 0);
}

int CampfireBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(FACING)->get2DDataValue() | (state->getValue(EXTINGUISHED) ? 4 : 0);
}

bool CampfireBlock::isCubeShaped(const BlockState*)
{
    return false;
}

bool CampfireBlock::isPathfindable(LevelSource*, const BlockPos&)
{
    return false;
}

EBlockRenderShape CampfireBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_CAMPFIRE;
}

bool CampfireBlock::isWaterBlocking() const
{
    return true;
}

bool CampfireBlock::canContainLiquid(const BlockState*) const
{
    return true;
}

const AABB* CampfireBlock::getShape(const BlockState*, LevelSource*, const BlockPos&)
{
    return CAMPFIRE_SHAPE;
}

bool CampfireBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void CampfireBlock::tick(Level* level, const BlockPos& pos, const BlockState*, Random*)
{
    if (canSurvive(level, pos, level->getBlockState(pos)))
        return;
    popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Items::coal, 2, 1)));
    level->setBlock(pos, Blocks::air->defaultBlockState(), 3, false);
}

void CampfireBlock::animateTick(const BlockState*, Level* level, const BlockPos& pos, Random* random)
{
    if (level->getBlockState(pos)->getValue(EXTINGUISHED))
        return;

    if (level->isRainingAt(pos.above()))
    {
        for (int i = 0; i < 4; i++)
        {
            double x = (float)pos.x + level->mRandom->nextFloat();
            double y = (float)pos.above().y;
            double z = (float)pos.z + level->mRandom->nextFloat();
            level->addParticle(PARTICLE_SMOKE, x, y, z, 0.0, 0.0, 0.0, arrayWithLength<int>());
        }
    }

    if (random->nextInt(5) == 0)
    {
        float x = (float)pos.x + level->mRandom->nextFloat();
        float y = (float)pos.y + level->mRandom->nextFloat() * 0.7f;
        float z = (float)pos.z + level->mRandom->nextFloat();
        level->addParticle(PARTICLE_LAVA, x, y, z, 0.0, 0.0, 0.0, arrayWithLength<int>());
        level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::GENERIC_EXTINGUISH_FIRE,
                         SoundSource::eSoundSource_Blocks, 1.0f, randomPitch(random), 16.0f);
    }
}

void CampfireBlock::neighborChanged(const BlockState* state, Level* level, const BlockPos& pos, Block*,
                                    const BlockPos&)
{
    if (!canSurvive(level, pos, state))
        level->addToTickNextTick(pos, level->getBlock(pos), 0);
    extinguish(level, pos, true);
    if (level->getLiquidBlockState(pos)->getMaterial() == Material::WATER)
    {
        boost::shared_ptr<CampfireBlockEntity> campfire = getCampfire(level, pos);
        if (campfire != NULL)
            campfire->dropContents(level);
    }
}

void CampfireBlock::onPlace(Level* level, const BlockPos& pos, const BlockState*)
{
    extinguish(level, pos, true);
}

void CampfireBlock::onRemove(Level* level, const BlockPos& pos, const BlockState* state)
{
    boost::shared_ptr<CampfireBlockEntity> campfire = getCampfire(level, pos);
    if (campfire != NULL)
        campfire->dropContents(level);
    BaseEntityBlock::onRemove(level, pos, state);
}

void CampfireBlock::spawnResources(Level* level, const BlockPos& pos, const BlockState*, float, int)
{
    if (level->mIsClientSide)
        return;
    popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Items::coal, 2, 1)));
}

bool CampfireBlock::mayPlace(Level* level, const BlockPos& pos)
{
    if (level->getLiquidBlockState(pos)->getMaterial() == Material::LAVA)
        return false;
    if (level->getBlock(pos.below()) == Blocks::campfire)
        return false;
    return Block::mayPlace(level, pos);
}

bool CampfireBlock::use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                        InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                        float hitZ, bool clientSide)
{
    not_null_ptr<ItemInstance> item = player->getItemInHand(hand);
    if (isIgniter(player, item))
        return relight(level, pos);
    if (isShovel(item))
        return extinguish(level, pos, false);

    Material* liquid = level->getLiquidBlockState(pos)->getMaterial();
    ItemInstance* result = FurnaceRecipes::getInstance()->getResult(item, FurnaceRecipes::COOKER_CAMPFIRE);
    if (liquid != Material::WATER && !item->isEmpty() && !result->isEmpty())
    {
        boost::shared_ptr<CampfireBlockEntity> campfire = getCampfire(level, pos);
        if (campfire != NULL && campfire->hasEmptySlot())
        {
            campfire->placeFood(
                not_null_ptr<ItemInstance>(new ItemInstance(item->getItem(), 1, item->getAuxValue())));
            level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::ITEMFRAME_ADD_ITEM, SoundSource::eSoundSource_Blocks,
                             1.0f, randomPitch(level->mRandom), 16.0f);
            if (!player->mAbilities.mInstabuild)
                item->shrink(1);
            return true;
        }
    }
    return Block::use(level, pos, state, player, hand, direction, hitX, hitY, hitZ, clientSide);
}

void CampfireBlock::stepOn(Level* level, const BlockPos& pos, boost::shared_ptr<Entity> entity)
{
    if (!level->getBlockState(pos)->getValue(EXTINGUISHED) && !entity->isFireImmune() && !entity->isSneaking()
        && eTYPE_DERIVED_FROM(EntityType::LIVING_ENTITY, entity->GetType())
        && !EnchantmentHelper::hasFrostWalker(boost::static_pointer_cast<LivingEntity>(entity)))
    {
        entity->hurt(DamageSource::IN_FIRE, 1.0f);
    }
    Block::stepOn(level, pos, entity);
}

const BlockState* CampfireBlock::getStateForPlacement(Level*, const BlockPos&, const Direction*, float, float, float,
                                                      int, boost::shared_ptr<LivingEntity> placer)
{
    int facing = (int)floorf(placer->mYRot / 90.0f + 0.5f) & 3;
    return defaultBlockState()->setValue(FACING, Direction::from2DDataValue(facing));
}

void CampfireBlock::entityInside(Level* level, const BlockPos& pos, const BlockState*,
                                 const boost::shared_ptr<Entity>& entity)
{
    if (!level->mIsClientSide && entity->isOnFire())
        relight(level, pos);
}

bool CampfireBlock::waterSpreadCausesSpawn()
{
    return false;
}

void CampfireBlock::playerDestroy(Level* level, boost::shared_ptr<Player>, const BlockPos& pos,
                                  const BlockState* state, boost::shared_ptr<BlockEntity>,
                                  not_null_ptr<ItemInstance> tool)
{
    if (isSilkTouchable() && EnchantmentHelper::getItemEnchantmentLevel(Enchantments::SILK_TOUCH, tool) > 0)
        popResource(level, pos, getSilkTouchItemInstance(state));
    else
        popResource(level, pos, not_null_ptr<ItemInstance>(new ItemInstance(Items::coal, 2, 1)));
}

bool CampfireBlock::isSilkTouchable()
{
    return true;
}

not_null_ptr<ItemInstance> CampfireBlock::getSilkTouchItemInstance(const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Item::byBlock(Blocks::campfire)));
}

bool CampfireBlock::canSurvive(Level* level, const BlockPos& pos, const BlockState*)
{
    return level->getLiquidBlockState(pos)->getMaterial() != Material::LAVA;
}

EPistonPushReaction CampfireBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_DESTROY;
}

not_null_ptr<ItemInstance> CampfireBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
    return not_null_ptr<ItemInstance>(new ItemInstance(Blocks::campfire));
}

void CampfireBlock::registerIcons(IconRegister* iconRegister)
{
    mFireIcon = iconRegister->registerIcon(FIRE_TEXTURE);
    mLogIcon = iconRegister->registerIcon(LOG_TEXTURE);
    mLitLogIcon = iconRegister->registerIcon(LIT_LOG_TEXTURE);
}

std::wstring CampfireBlock::getTileItemIconName()
{
    return L"campfire_carried";
}

TextureAtlasSprite* CampfireBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mFireIcon;
    if (direction == Direction::DOWN)
        return mLogIcon;
    return mLitLogIcon;
}

BlockStateDefinition* CampfireBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING, EXTINGUISHED};
    return new BlockStateDefinition(this, properties, 2);
}

boost::shared_ptr<BlockEntity> CampfireBlock::newBlockEntity(Level*, int)
{
    return boost::shared_ptr<BlockEntity>(new CampfireBlockEntity());
}

bool CampfireBlock::extinguish(Level* level, const BlockPos& pos, bool needWater)
{
    bool wet = level->getLiquidBlockState(pos)->getMaterial() == Material::WATER
               || level->getLiquidBlockState(pos.above())->getMaterial() == Material::WATER;
    if (!wet && needWater)
        return false;
    if (level->getBlockState(pos)->getValue(EXTINGUISHED))
        return false;
    const BlockState* state = level->getBlockState(pos)->setValue<bool>(EXTINGUISHED, true);
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::FIRE_EXTINGUISH, SoundSource::eSoundSource_Blocks, 1.0f,
                     randomPitch(level->mRandom), 16.0f);
    level->setBlock(pos, state, 3, false);
    return true;
}

bool CampfireBlock::relight(Level* level, const BlockPos& pos)
{
    if (level->getLiquidBlockState(pos)->getMaterial() == Material::WATER)
        return false;
    const BlockState* state = level->getBlockState(pos);
    if (!state->getValue(EXTINGUISHED) || state->getBlock() != Blocks::campfire)
        return false;
    state = state->setValue<bool>(EXTINGUISHED, false);
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::FLINTANDSTEEL_USE, SoundSource::eSoundSource_Blocks, 1.0f,
                     randomPitch(level->mRandom), 16.0f);
    level->setBlock(pos, state, 3, false);
    return true;
}

bool CampfireBlock::isIgniter(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> item)
{
    if (item->getItem() == Items::flintAndSteel || item->getItem() == Items::fireCharge)
        return true;
    return EnchantmentHelper::getEnchantmentLevel(Enchantments::FIRE_ASPECT, player) > 0;
}

bool CampfireBlock::isShovel(not_null_ptr<ItemInstance> item)
{
    Item* held = item->getItem();
    return held == Items::ironShovel || held == Items::woodenShovel || held == Items::stoneShovel
           || held == Items::diamondShovel || held == Items::goldenShovel;
}

boost::shared_ptr<CampfireBlockEntity> CampfireBlock::getCampfire(Level* level, const BlockPos& pos)
{
    boost::shared_ptr<BlockEntity> entity = level->getBlockEntity(pos);
    if (entity == NULL || !eTYPE_DERIVED_FROM(BlockEntityType::CAMPFIRE, entity->GetType()))
        return boost::shared_ptr<CampfireBlockEntity>();
    return boost::static_pointer_cast<CampfireBlockEntity>(entity);
}
