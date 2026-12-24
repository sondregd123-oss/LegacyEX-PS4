#include "game/core/Pillager.hpp"

#include <typeinfo>
#include <vector>

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/core/Difficulty.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/EquipmentSlot.hpp"
#include "game/core/InteractionHand.hpp"
#include "game/core/Mth.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/entity/ai/ChargeHeldItemGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/HurtByTargetGoal.hpp"
#include "game/entity/ai/MeleeAttackGoal.hpp"
#include "game/entity/ai/NearestAttackableTargetGoal.hpp"
#include "game/entity/ai/RandomLookAroundGoal.hpp"
#include "game/entity/ai/RandomStrollGoal.hpp"
#include "game/entity/ai/RangedAttackGoal.hpp"
#include "game/entity/mob/AgableMob.hpp"
#include "game/entity/mob/EntityDataSerializers.hpp"
#include "game/entity/mob/MobEffectInstance.hpp"
#include "game/entity/mob/MobEffects.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/entity/projectile/TippableArrow.hpp"
#include "game/item/CrossbowItem.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/biome/arrayWithLength.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/Predicate.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/RaidConfiguration.hpp"
#include "game/world/generation/Villager.hpp"
#include "game/world/generation/VillagerGolem.hpp"
#include "game/core/WanderingTrader.hpp"

const EntityDataAccessor<int>* Pillager::DATA_CHARGE_AMOUNT;

class PillagerNotBabySelector : public Predicate<boost::shared_ptr<Entity> >
{
public:
    virtual bool apply(boost::shared_ptr<Entity> entity) const
    {
        if (!eTYPE_DERIVED_FROM(EntityType::AGABLE_MOB, entity->GetType()))
            return true;
        return !boost::static_pointer_cast<AgableMob>(entity)->isBaby();
    }
};

static PillagerNotBabySelector sNotBabySelector;

Pillager::Pillager(Level* level)
    : Monster(level), mMeleeGoal(NULL), mRangedGoal(NULL), mRangedGoalActive(true),
      mRaidConfiguration(new RaidConfiguration())
{
    fjDerivedCtorCalls();
    setSize(0.6f, 1.95f);
    mCategories |= EntityCategory::eEntityCategory_Humanoid | EntityCategory::eEntityCategory_Monster;
}

Pillager::~Pillager()
{
    delete mMeleeGoal;
    delete mRangedGoal;
    delete mRaidConfiguration;
}

Entity* Pillager::create(Level* level)
{
    return new Pillager(level);
}

void Pillager::staticCtor()
{
    DATA_CHARGE_AMOUNT = SynchedEntityData::defineId<int>(EntityType::PILLAGER, EntityType::MONSTER,
                                                          EntityDataSerializers::INT);
}

void Pillager::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::PILLAGER);
}

bool Pillager::isCaptain()
{
    return getSharedFlag(FLAG_CAPTAIN);
}

void Pillager::setCaptain(bool captain)
{
    setSharedFlag(FLAG_CAPTAIN, captain);
}

void Pillager::registerGoals()
{
    Mob::registerGoals();
    mMeleeGoal = new MeleeAttackGoal(this, 1.0, false);
    mRangedGoal = new RangedAttackGoal(this, this, 1.0, 20, 20, 6.0f, true);

    std::vector<not_null_ptr<ItemInstance> > projectiles;
    projectiles.push_back(not_null_ptr<ItemInstance>(new ItemInstance(Items::arrow)));

    mGoalSelector.addGoal(0, new FloatGoal(this), true);
    mGoalSelector.addGoal(3, new ChargeHeldItemGoal(this, projectiles), true);
    mGoalSelector.addGoal(4, mRangedGoal, false);
    mGoalSelector.addGoal(5, new RandomStrollGoal(this, 1.0), true);
    mGoalSelector.addGoal(6, new LookAtPlayerGoal(this, typeid(Player), 8.0f, 1.0f), true);
    mGoalSelector.addGoal(6, new RandomLookAroundGoal(this), true);

    arrayWithLength<unsigned long long> ignoredTypes(3, true);
    ignoredTypes.data[0] = EntityType::PILLAGER;
    ignoredTypes.data[1] = EntityType::VINDICATION_ILLAGER;
    ignoredTypes.data[2] = EntityType::EVOCATION_ILLAGER;
    mTargetSelector.addGoal(1, new HurtByTargetGoal(this, true, ignoredTypes), true);
    mTargetSelector.addGoal(2, new NearestAttackableTargetGoal(this, typeid(Player), true, false, false), true);
    mTargetSelector.addGoal(2, new NearestAttackableTargetGoal(this, typeid(VillagerGolem), true, false, false), true);
    mTargetSelector.addGoal(2, new NearestAttackableTargetGoal(this, typeid(WanderingTrader), true, false, true), true);
    mTargetSelector.addGoal(2,
                            new NearestAttackableTargetGoal(this, typeid(Villager), 10, true, false, &sNotBabySelector,
                                                            false, false),
                            true);
}

void Pillager::registerAttributes()
{
    Monster::registerAttributes();
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.35f);
    getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->setBaseValue(64.0);
    getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(24.0);
}

void Pillager::defineSynchedData()
{
    Monster::defineSynchedData();
    mEntityData->createDateItem(DATA_CHARGE_AMOUNT, 0);
}

void Pillager::addAdditonalSaveData(CompoundTag* tag)
{
    Monster::addAdditonalSaveData(tag);
    mRaidConfiguration->save(tag);
}

void Pillager::readAdditionalSaveData(CompoundTag* tag)
{
    Monster::readAdditionalSaveData(tag);
    mRaidConfiguration->load(tag);
}

void Pillager::onLoadedFromSave()
{
    mRaidConfiguration->onLoaded(this);
}

bool Pillager::shouldTick()
{
    return mRaidConfiguration->wasLoadedAsRaider() || Monster::shouldTick();
}

void Pillager::fireEvent(const std::wstring& event)
{
    if (event == L"minecraft:spawn_for_raid")
        mRaidConfiguration->apply(this, &mGoalSelector, 5, 1.0f);
}

DwellerComponent* Pillager::getDweller()
{
    return mRaidConfiguration->getDweller();
}

void Pillager::die(const DamageSource* source)
{
    if (isCaptain() && mLastHurtByPlayer != NULL && MobEffects::BAD_OMEN != NULL)
    {
        mLastHurtByPlayer->addEffect(new MobEffectInstance(MobEffects::BAD_OMEN, 120000), boost::shared_ptr<Entity>());
        mLevel->broadcastEntityEvent(mLastHurtByPlayer, 43, 0);
    }
    Monster::die(source);
}

MobGroupData* Pillager::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                         const std::wstring& reason)
{
    MobGroupData* result = Mob::finalizeMobSpawn(difficulty, data, std::wstring(L""));
    populateDefaultEquipmentSlots(difficulty);
    populateDefaultEquipmentEnchantments(difficulty);
    return result;
}

void Pillager::populateDefaultEquipmentSlots(const DifficultyInstance& difficulty)
{
    Mob::populateDefaultEquipmentSlots(difficulty);
    setDropChance(EquipmentSlot::HEAD, 1.0f);
}

void Pillager::customServerAiStep()
{
    Monster::customServerAiStep();
    if (mLevel->mIsClientSide || getTarget() == NULL)
        return;

    if (!isUnderLiquid(Material::WATER))
    {
        if (!mRangedGoalActive)
        {
            mGoalSelector.removeGoal(mMeleeGoal);
            mGoalSelector.addGoal(4, mRangedGoal, false);
            mRangedGoalActive = true;
        }
    }
    else if (mRangedGoalActive)
    {
        mRangedGoal->stop();
        mGoalSelector.removeGoal(mRangedGoal);
        mGoalSelector.addGoal(4, mMeleeGoal, false);
        mRangedGoalActive = false;
    }
}

int Pillager::getChargeAmount()
{
    return mEntityData->get(DATA_CHARGE_AMOUNT);
}

void Pillager::setChargeAmount(int chargeAmount)
{
    mEntityData->set(DATA_CHARGE_AMOUNT, chargeAmount, true);
}

void Pillager::performRangedAttack(boost::shared_ptr<LivingEntity> target, float distanceFactor)
{
    boost::shared_ptr<LivingEntity> self = boost::static_pointer_cast<LivingEntity>(shared_from_this());
    boost::shared_ptr<TippableArrow> arrow(new TippableArrow(mLevel, self));
    if (target != NULL)
    {
        double dx = target->mX - mX;
        double dz = target->mZ - mZ;
        double horizontal = Mth::sqrt(dx * dx + dz * dz);
        double dy = target->mBoundingBox->mMinY + target->mBbHeight / 3.0f - arrow->mY + horizontal * 0.2;
        arrow->shoot(dx, dy, dz, 1.6f, static_cast<float>(14 - mLevel->getDifficulty()->getId() * 4));
        float pitch = 1.0f / (mLevel->mRandom->nextFloat() * 0.5f + 1.8f)
                      + (mLevel->mRandom->nextBoolean() ? 0.63f : 0.43f);
        mLevel->playSound(boost::shared_ptr<Player>(), mX, mY, mZ, SoundEvents::CROSSBOW_SHOOT,
                          SoundSource::eSoundSource_Players, 1.0f, pitch, 16.0f);
        mLevel->addEntity(arrow);
    }
    not_null_ptr<ItemInstance> held = getItemInHand(InteractionHand::eInteractionHand_MainHand);
    if (!held->isEmpty())
        CrossbowItem::setCharged(held, false);
}

bool Pillager::isAggressive()
{
    return false;
}

void Pillager::setAggressive(bool)
{
}

ResourceLocation* Pillager::getDefaultLootTable()
{
    if (mRaidConfiguration->isRaider())
        return &BuiltInLootTables::PILLAGER_RAID;
    return &BuiltInLootTables::PILLAGER;
}

ResourceLocation* Pillager::getDefaultGearTable()
{
    if (isCaptain())
        return &BuiltInLootTables::PILLAGER_CAPTAIN_EQUIPMENT;
    return &BuiltInLootTables::PILLAGER_GEAR;
}

const SoundEvent* Pillager::getAmbientSound()
{
    return SoundEvents::PILLAGER_AMBIENT;
}

const SoundEvent* Pillager::getHurtSound(const DamageSource*)
{
    return SoundEvents::PILLAGER_HURT;
}

const SoundEvent* Pillager::getDeathSound()
{
    return SoundEvents::PILLAGER_DEATH;
}

uint64_t Pillager::GetType()
{
    return EntityType::PILLAGER;
}
