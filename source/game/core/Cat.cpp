#include "game/core/Cat.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/core/StringIds.hpp"
#include "game/core/EntityType.hpp"

#include <typeinfo>

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/Bat.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/core/DyeColor.hpp"
#include "game/core/Fish.hpp"
#include "game/core/GenericStats.hpp"
#include "game/core/Parrot.hpp"
#include "game/core/RiderPositionOverrides.hpp"
#include "game/core/Turtle.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/entity/ai/AvoidEntityGoal.hpp"
#include "game/entity/ai/BreedGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/FollowOwnerGoal.hpp"
#include "game/entity/ai/LeapAtTargetGoal.hpp"
#include "game/entity/ai/MoveControl.hpp"
#include "game/entity/ai/NonTameRandomTargetGoal.hpp"
#include "game/entity/ai/OcelotAttackGoal.hpp"
#include "game/entity/ai/DropItemForGoal.hpp"
#include "game/entity/ai/PetSleepWithOwnerGoal.hpp"
#include "game/entity/ai/SitGoal.hpp"
#include "game/entity/ai/TemptGoal.hpp"
#include "game/entity/ai/WaterAvoidingRandomStrollGoal.hpp"
#include "game/entity/mob/AgableMob.hpp"
#include "game/entity/mob/Animal.hpp"
#include "game/entity/mob/Entity.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/entity/mob/EntityDataSerializers.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/MobGroupData.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/item/FishFoodItem.hpp"
#include "game/item/FoodItem.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemId.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/SpawnEggItem.hpp"
#include "game/item/not_null_ptr.hpp"
#include "game/ui/EntityTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/util/Rabbit.hpp"
#include "game/world/Level.hpp"
#include "game/world/biome/arrayWithLength.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/CatSitOnBlockGoal.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/generation/Player.hpp"
#ifdef MINECRAFT_PC
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/VillageManager.hpp"
#endif

const EntityDataAccessor<int>* Cat::DATA_CAT_TYPE = NULL;
const EntityDataAccessor<bool>* Cat::DATA_IS_TEMPTED = NULL;
const EntityDataAccessor<int>* Cat::DATA_COLLAR_COLOR = NULL;

static const int CAT_COLLAR_COLOR_MASK = 15;

Cat::Cat(Level* level)
    : TamableAnimal(level),
      mAvoidPlayersGoal(NULL),
      mTemptGoal(NULL),
      mLieDownAmount(0.0f),
      mLieDownAmountO(0.0f),
      mRelaxStateOneAmount(0.0f),
      mRelaxStateOneAmountO(0.0f)
{
#ifdef MINECRAFT_PC
    mDweller = NULL;
    mGiftGoal = NULL;
#endif
    fjDerivedCtorCalls();
    setSize(0.6f, 0.8f);
}

Cat::~Cat()
{
    delete mTemptGoal;
#ifdef MINECRAFT_PC
    delete mDweller;
#endif
}

Entity* Cat::create(Level* level)
{
    return new Cat(level);
}

void Cat::staticCtor()
{
    DATA_CAT_TYPE = SynchedEntityData::defineId<int>(EntityType::CAT, EntityType::TAMABLE_ANIMAL,
                                                     EntityDataSerializers::INT);
    DATA_IS_TEMPTED = SynchedEntityData::defineId<bool>(EntityType::CAT, EntityType::TAMABLE_ANIMAL,
                                                        EntityDataSerializers::BOOLEAN);
    DATA_COLLAR_COLOR = SynchedEntityData::defineId<int>(EntityType::CAT, EntityType::TAMABLE_ANIMAL,
                                                         EntityDataSerializers::INT);
}

void Cat::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::CAT);
}

bool Cat::isSittingOnBlock()
{
    return (mEntityData->get(TamableAnimal::DATA_FLAGS) & 2) > 0;
}

void Cat::setSittingOnBlock(bool sitting)
{
    unsigned char flags = mEntityData->get(TamableAnimal::DATA_FLAGS);
    mEntityData->set(TamableAnimal::DATA_FLAGS,
                     sitting ? static_cast<unsigned char>(flags | 2) : static_cast<unsigned char>(flags & ~2), true);
}

const DyeColor* Cat::getCollarColor()
{
    return DyeColor::byItemData(mEntityData->get(DATA_COLLAR_COLOR) & CAT_COLLAR_COLOR_MASK);
}

void Cat::setCollarColor(const DyeColor* color)
{
    mEntityData->set(DATA_COLLAR_COLOR, color->getItemData() & CAT_COLLAR_COLOR_MASK, true);
}

float Cat::getLieDownAmount(float partialTicks)
{
    return mLieDownAmountO + (mLieDownAmount - mLieDownAmountO) * partialTicks;
}

float Cat::getRelaxStateOneAmount(float partialTicks)
{
    return mRelaxStateOneAmountO + (mRelaxStateOneAmount - mRelaxStateOneAmountO) * partialTicks;
}

void Cat::registerGoals()
{
#ifdef MINECRAFT_PC
    delete mDweller;
    mDweller = new DwellerComponent(this, VillageDwelling::ROLE_PASSIVE, 60, 40, false, true, 0, 10.0f);
#endif
    delete mSitGoal;
    mSitGoal = new SitGoal(this);

    static Item* temptItems[2] = {Items::fish, Items::fish};
    static int temptAuxValues[2] = {static_cast<int>(FishFoodItem::Type::COD->getId()),
                                    static_cast<int>(FishFoodItem::Type::SALMON->getId())};

    arrayWithLength<Item*> items;
    items.data = temptItems;
    items.length = 2;

    arrayWithLength<int> auxValues;
    auxValues.data = temptAuxValues;
    auxValues.length = 2;

    mTemptGoal = new TemptGoal(this, 0.6, items, true, auxValues);

    mGoalSelector.addGoal(1, new FloatGoal(this), true);
    mGoalSelector.addGoal(2, new PetSleepWithOwnerGoal(this), true);
    mGoalSelector.addGoal(3, mSitGoal, false);
    mGoalSelector.addGoal(4, mTemptGoal, false);
    mGoalSelector.addGoal(5, new FollowOwnerGoal(this, 1.0, 10.0f, 5.0f), true);
    mGoalSelector.addGoal(6, new CatSitOnBlockGoal(this, 0.8), true);
    mGoalSelector.addGoal(7, new LeapAtTargetGoal(this, 0.3f), true);
    mGoalSelector.addGoal(8, new OcelotAttackGoal(this), true);
    mGoalSelector.addGoal(9, new BreedGoal(this, 0.8), true);
    mGoalSelector.addGoal(
        10, new WaterAvoidingRandomStrollGoal(this, 0.8, WaterAvoidingRandomStrollGoal::PROBABILITY / 100.0f), true);
    mGoalSelector.addGoal(11, new LookAtPlayerGoal(this, typeid(Player), 10.0f, 0.02f), true);
    mGoalSelector.addGoal(12, new LookAtPlayerGoal(this, typeid(Fish), 10.0f, 0.02f), true);
    mGoalSelector.addGoal(12, new LookAtPlayerGoal(this, typeid(Parrot), 10.0f, 0.02f), true);
    mGoalSelector.addGoal(12, new LookAtPlayerGoal(this, typeid(Bat), 10.0f, 0.02f), true);

    mTargetSelector.addGoal(1, new NonTameRandomTargetGoal(this, typeid(Rabbit), false, NULL, true), true);
    mTargetSelector.addGoal(
        1, new NonTameRandomTargetGoal(this, typeid(Turtle), false, Turtle::BABY_ON_LAND_SELECTOR, false), true);
}

void Cat::defineSynchedData()
{
    TamableAnimal::defineSynchedData();
    int catType = TYPE_WHITE;
    mEntityData->createDateItem(DATA_CAT_TYPE, catType);
    bool tempted = false;
    mEntityData->createDateItem(DATA_IS_TEMPTED, tempted);
    mEntityData->define(DATA_COLLAR_COLOR, DyeColor::RED->getItemData());
}

void Cat::aiStep()
{
    Animal::aiStep();

    if (!mLevel->mIsClientSide)
        return;

    mLieDownAmountO = mLieDownAmount;
    mRelaxStateOneAmountO = mRelaxStateOneAmount;
    if (isLying())
    {
        mLieDownAmount = mLieDownAmount + 0.15f < 1.0f ? mLieDownAmount + 0.15f : 1.0f;
        mRelaxStateOneAmount = mRelaxStateOneAmount + 0.08f < 1.0f ? mRelaxStateOneAmount + 0.08f : 1.0f;
    }
    else
    {
        mLieDownAmount = mLieDownAmount - 0.22f > 0.0f ? mLieDownAmount - 0.22f : 0.0f;
        mRelaxStateOneAmount = mRelaxStateOneAmount - 0.13f > 0.0f ? mRelaxStateOneAmount - 0.13f : 0.0f;
    }

    if (mLieDownAmount > 0.0f && mLieDownAmountO <= 0.0f)
        playSound(SoundEvents::CAT_PURR, 1.0f, 1.0f);
}

void Cat::customServerAiStep()
{
#ifdef MINECRAFT_PC
    if (mGiftGoal != NULL && mGiftGoal->isFinished())
    {
        mGoalSelector.removeGoal(mGiftGoal);
        mGiftGoal = NULL;
    }
#endif
    if (getMoveControl()->hasWanted())
    {
        double speedModifier = getMoveControl()->getSpeedModifier();
        if (speedModifier == 0.6)
        {
            setSneaking(true);
            setSprinting(false);
        }
        else if (speedModifier == 1.33)
        {
            setSneaking(false);
            setSprinting(true);
        }
        else
        {
            setSneaking(false);
            setSprinting(false);
        }
    }
    else
    {
        setSneaking(false);
        setSprinting(false);
    }

    mEntityData->set(DATA_IS_TEMPTED, mTemptGoal == NULL || mTemptGoal->isRunning(), true);
}

bool Cat::removeWhenFarAway()
{
    return Animal::removeWhenFarAway() && !isTame() && mTickCount > 2400;
}

void Cat::registerAttributes()
{
    Mob::registerAttributes();
    getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(10.0);
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.30000001192092896);
}

void Cat::causeFallDamage(float, float)
{
}

void Cat::addAdditonalSaveData(CompoundTag* tag)
{
    TamableAnimal::addAdditonalSaveData(tag);
    tag->putInt(L"CatType", getCatType());
    tag->putByte(L"CollarColor", static_cast<unsigned char>(getCollarColor()->getItemData()));
}

void Cat::readAdditionalSaveData(CompoundTag* tag)
{
    TamableAnimal::readAdditionalSaveData(tag);
    setCatType(tag->getInt(L"CatType"));
    if (tag->contains(L"CollarColor"))
        setCollarColor(DyeColor::byItemData(tag->getByte(L"CollarColor")));
}

const SoundEvent* Cat::getAmbientSound()
{
    if (!isTame())
        return SoundEvents::CAT_STRAY_AMBIENT;
    if (isInLove())
        return SoundEvents::CAT_PURR;
    if (mRandom->nextInt(4) == 0)
        return SoundEvents::CAT_PURREOW;
    return SoundEvents::CAT_AMBIENT;
}

const SoundEvent* Cat::getHurtSound(const DamageSource*)
{
    return SoundEvents::CAT_HURT;
}

const SoundEvent* Cat::getDeathSound()
{
    return SoundEvents::CAT_DEATH;
}

const SoundEvent* Cat::getEatingSound()
{
    return SoundEvents::CAT_EAT;
}

float Cat::getSoundVolume()
{
    return 0.4f;
}

bool Cat::doHurtTarget(boost::shared_ptr<Entity> target)
{
    EntityDamageSource* source = DamageSource::CreateMobAttack(boost::dynamic_pointer_cast<Mob>(shared_from_this()));
    bool hurtTarget = target->hurt(source, 3.0f);
    delete source;
    return hurtTarget;
}

bool Cat::hurt(const DamageSource* source, float damage)
{
    if (isInvulnerableTo(source))
        return false;

    mSitGoal->wantToSit(false);
    return Animal::hurt(source, damage);
}

ResourceLocation* Cat::getDefaultLootTable()
{
    return &BuiltInLootTables::CAT;
}

bool Cat::mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
{
    not_null_ptr<ItemInstance> item = player->getItemInHand(hand);

    if (!isTame())
    {
        if ((mEntityData->get(DATA_IS_TEMPTED) || (!isBaby() && player->mAbilities.mInstabuild)) && isFood(item)
            && player->distanceToSqr(shared_from_this()) < 9.0)
        {
            if (!player->mAbilities.mInstabuild)
                item->shrink(1);

            mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::EAT_ITEM_PARTICLES,
                                         Item::getId(item->getItem()));

            if (!mLevel->mIsClientSide)
            {
                if (mRandom->nextInt(3) == 0)
                {
                    tame(player);
                    mSitGoal->wantToSit(true);
                    player->awardStat(GenericStats::tamedEntity(EntityType::CAT),
                                      GenericStats::param_tamedEntity(EntityType::CAT));
                    spawnTamingParticles(true);
                    mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::TAMING_SUCCEEDED, 0);
                }
                else
                {
                    spawnTamingParticles(false);
                    mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::TAMING_FAILED, 0);
                }
            }
            return true;
        }

        if (AgeUpBaby(player, item))
            return true;
        return AgableMob::mobInteract(player, hand);
    }

    if (!item->isEmpty())
    {
        FoodItem* food = dynamic_cast<FoodItem*>(item->getItem());
        if (food != NULL && isFood(item) && getHealth() < getMaxHealth())
        {
            if (!player->mAbilities.mInstabuild)
                item->shrink(1);

            mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::EAT_ITEM_PARTICLES,
                                         Item::getId(item->getItem()));
            heal(static_cast<float>(food->getNutrition(item)));
            if (item->getCount() <= 0)
                player->mInventory->setItem(player->mInventory->m_selected, ItemInstance::EMPTY);
            return true;
        }
    }

    if (isOwnedBy(player))
    {
        bool keepSitting = false;
        if (item->getItem() == Items::nameTag && item->hasCustomHoverName())
            keepSitting = !hasCustomName() || item->getHoverName() != getCustomName();

        if (!item->isEmpty())
        {
            if (item->getItem() == Items::spawnEgg && item->getAuxValue() == 113)
                keepSitting = true;
            else if (!keepSitting)
                keepSitting = item->getItem() == Items::lead;
        }

        if (item->getItem() == Items::dye)
        {
            const DyeColor* color = DyeColor::byItemData(item->getAuxValue());
            if (color != getCollarColor())
            {
                setCollarColor(color);
                if (!player->mAbilities.mInstabuild)
                    item->shrink(1);
                return true;
            }
        }

        if (!mLevel->mIsClientSide && !isLeashedToPlayer(player) && !isFood(item) && !keepSitting)
            mSitGoal->wantToSit(!isSitting());
    }

    return Animal::mobInteract(player, hand);
}

boost::shared_ptr<AgableMob> Cat::getBreedOffspring(boost::shared_ptr<AgableMob>)
{
    boost::shared_ptr<Cat> offspring(new Cat(mLevel));

    if (isTame())
    {
        offspring->setOwnerUUID(getOwnerUUID());
        offspring->setTame(true);
        offspring->setCollarColor(getCollarColor());
    }
    offspring->setCatType(getCatType());

    return offspring;
}

bool Cat::isFood(const not_null_ptr<ItemInstance>& item)
{
    if (item->getItem() != Items::fish)
        return false;
    FishFoodItem::Type* type = FishFoodItem::Type::getById(item->getAuxValue());
    return type == FishFoodItem::Type::COD || type == FishFoodItem::Type::SALMON;
}

bool Cat::canMate(const boost::shared_ptr<Animal>& other)
{
    if (other == shared_from_this())
        return false;
    if (!isTame())
        return false;

    boost::shared_ptr<Cat> cat = boost::dynamic_pointer_cast<Cat>(other);
    if (cat == NULL)
        return false;
    if (!cat->isTame())
        return false;

    return isInLove() && cat->isInLove();
}

int Cat::getCatType()
{
    return mEntityData->get(DATA_CAT_TYPE);
}

void Cat::setCatType(int catType)
{
    mEntityData->set(DATA_CAT_TYPE, catType, true);
}

bool Cat::checkSpawnRules()
{
    return mLevel->mRandom->nextInt(3) != 0;
}

bool Cat::checkSpawnObstruction()
{
    if (mLevel->isUnobstructed(mBoundingBox)
        && mLevel->getCollisionAABBs(shared_from_this(), mBoundingBox, false, false, false)->empty()
        && !mLevel->containsAnyLiquid(mBoundingBox))
    {
        BlockPos pos(mX, mBoundingBox->mMinY, mZ);
        if (pos.y >= mLevel->getSeaLevel())
        {
            const BlockState* below = mLevel->getBlockState(pos.below());
            Block* block = below->getBlock();
            if (block == Blocks::grass || below->getMaterial() == Material::LEAVES)
                return true;
        }
    }
    return false;
}

std::wstring Cat::getName()
{
    if (hasCustomName())
        return getCustomName();
    return TamableAnimal::getName();
}

MobGroupData* Cat::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                    const std::wstring& dataString)
{
    data = Mob::finalizeMobSpawn(difficulty, data, std::wstring(L""));
    setCatType(mRandom->nextInt(TYPE_COUNT));
    if (dataString == L"spawn_midnight_cat")
        setCatType(TYPE_ALL_BLACK);
    return data;
}

void Cat::positionRider(const boost::shared_ptr<Entity>& passenger)
{
    if (!RiderPositionOverrides::OverridePosition(shared_from_this(), passenger))
        passenger->setPos(mX, mY + 0.25 + passenger->getRidingHeight(), mZ);

    if (eTYPE_DERIVED_FROM(EntityType::LIVING_ENTITY, passenger->GetType()))
    {
        boost::shared_ptr<LivingEntity> living = boost::static_pointer_cast<LivingEntity>(passenger);
        living->mYBodyRot = mYBodyRot;
    }
}

unsigned int Cat::GetInteractTooltip(const EntityTooltipDataHolder& tooltipData)
{
    int itemId = Item::getId(tooltipData.m_pItemInstance->getItem());

    if (itemId == ItemId::SPAWN_EGG && SpawnEggItem::fjGetType(tooltipData.m_pItemInstance) == EntityType::CAT)
        return IDS_TOOLTIPS_PLACE;

    if (isLeashedToPlayer(tooltipData.m_pPlayer))
        return IDS_TOOLTIPS_UNLEASH;

    if (itemId == ItemId::LEAD)
    {
        if (!isLeashed() && isOwnedBy(tooltipData.m_pPlayer))
            return IDS_TOOLTIPS_LEASH;
        return IDS_NONE;
    }

    if (!isPassenger() && itemId == ItemId::NAME_TAG && tooltipData.m_pItemInstance->hasCustomHoverName())
    {
        if (!hasCustomName() || !(tooltipData.m_pItemInstance->getHoverName() == getCustomName()))
            return IDS_TOOLTIPS_NAME;
    }

    bool food = isFood(tooltipData.m_pItemInstance);
    if (!isTame())
    {
        if (!food)
            return IDS_NONE;
        if (mEntityData->get(DATA_IS_TEMPTED) || (!isBaby() && tooltipData.m_pPlayer->mAbilities.mInstabuild))
        {
            if (tooltipData.m_pPlayer->distanceToSqr(shared_from_this()) < 9.0 && getPassengers()->empty())
                return IDS_TOOLTIPS_TAME;
            return IDS_NONE;
        }
        if (isBaby())
            return IDS_TOOLTIPS_FEED;
        return IDS_NONE;
    }

    if (food)
    {
        if (isBaby())
            return IDS_TOOLTIPS_FEED;
        if (getHealth() < getMaxHealth())
            return IDS_TOOLTIPS_HEAL;
        if (!isInLove() && !isBaby() && !isBreedCoolingDown())
            return IDS_TOOLTIPS_LOVEMODE;
        return IDS_NONE;
    }

    if (isOwnedBy(tooltipData.m_pPlayer))
    {
        if (itemId == ItemId::DYE
            && DyeColor::byItemData(tooltipData.m_pItemInstance->getAuxValue()) != getCollarColor())
            return IDS_TOOLTIPS_DYECOLLAR;

        if (!isSittingOnBlock())
        {
            if (isSitting())
                return IDS_TOOLTIPS_FOLLOWME;
            return IDS_TOOLTIPS_SIT;
        }
    }
    return IDS_NONE;
}

void Cat::reassessTameGoals()
{
    if (mAvoidPlayersGoal == NULL)
        mAvoidPlayersGoal = new AvoidEntityGoal(this, typeid(Player), 16.0f, 0.8, 1.33);

    mGoalSelector.removeGoal(mAvoidPlayersGoal);

    if (!isTame())
        mGoalSelector.addGoal(4, mAvoidPlayersGoal, true);
}

uint64_t Cat::GetType()
{
    return EntityType::CAT;
}

#ifdef MINECRAFT_PC
DwellerComponent* Cat::getDweller()
{
    return mDweller;
}

void Cat::addGiftGoal()
{
    if (mGiftGoal != NULL)
        mGoalSelector.removeGoal(mGiftGoal);
    mGiftGoal = new DropItemForGoal(this, 1.0, 1.0, 5, 2, 0.7f, 0.74999f, 0.8f, 5.0f, 6.0f, EntityType::PLAYER,
                                    &BuiltInLootTables::CAT_GIFT);
    mGoalSelector.addGoal(0, mGiftGoal, true);
}
#endif
