#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/core/EntityType.hpp"
#include "game/world/block/Predicate.hpp"
#include "game/entity/mob/AgableMob.hpp"
#include "game/core/VindicationIllager.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/MeleeAttackGoal.hpp"
#include "game/entity/ai/RandomStrollGoal.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/entity/ai/HurtByTargetGoal.hpp"
#include "game/world/generation/Player.hpp"
#include "game/core/SnowMan.hpp"
#include "game/world/generation/Villager.hpp"
#include "game/world/generation/VillagerGolem.hpp"
#include "game/core/WanderingTrader.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/client/audio/SoundEvents.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include <boost/assert.hpp>
#ifdef MINECRAFT_PC
#include "game/core/EquipmentSlot.hpp"
#include "game/entity/mob/MobEffectInstance.hpp"
#include "game/entity/mob/MobEffects.hpp"
#include "game/world/generation/RaidConfiguration.hpp"
#include "platform/pc/PcUpdate114.hpp"
#endif

static const std::wstring JOHNNY_KEY(L"Johnny");

VindicationIllager::VindicationIllager(Level* level) : AbstractIllager(level)
{
    fjDerivedCtorCalls();
    setSize(0.6f, 1.95f);
    mJohnny = false;
#ifdef MINECRAFT_PC
    mRaidConfiguration = PcUpdate114Enabled() ? new RaidConfiguration() : NULL;
#endif
    mCategories |= EntityCategory::eEntityCategory_Humanoid | EntityCategory::eEntityCategory_Monster;
}
Entity* VindicationIllager::create(Level* level)
{
    return new VindicationIllager(level);
}
void VindicationIllager::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::VINDICATION_ILLAGER);
}
class VindicatorNotBabySelector : public Predicate<boost::shared_ptr<Entity> >
{
public:
    virtual bool apply(boost::shared_ptr<Entity> entity) const
    {
        if (!eTYPE_DERIVED_FROM(EntityType::AGABLE_MOB, entity->GetType()))
            return true;
        return !boost::static_pointer_cast<AgableMob>(entity)->isBaby();
    }
};

static VindicatorNotBabySelector sNotBabySelector;

void VindicationIllager::registerGoals()
{
    Mob::registerGoals();
    mGoalSelector.addGoal(0, new FloatGoal(this), true);
    mGoalSelector.addGoal(4, new MeleeAttackGoal(this, 1.0, false), true);
    mGoalSelector.addGoal(8, new RandomStrollGoal(this, 0.6), true);
    mGoalSelector.addGoal(9, new LookAtPlayerGoal(this, typeid(Player), 3.0f, 1.0f), true);
    mGoalSelector.addGoal(10, new LookAtPlayerGoal(this, typeid(Mob), 8.0f), true);
    arrayWithLength<unsigned long long> alertTypes(1, true);
    alertTypes.data[0] = EntityType::VINDICATION_ILLAGER;
    mTargetSelector.addGoal(1, new HurtByTargetGoal(this, true, alertTypes), true);
    mTargetSelector.addGoal(2, new NearestAttackableTargetGoal(this, typeid(Player), true, false, false), true);
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        mTargetSelector.addGoal(3,
                                new NearestAttackableTargetGoal(this, typeid(Villager), 10, true, false,
                                                                &sNotBabySelector, false, false),
                                true);
    else
#endif
        mTargetSelector.addGoal(3, new NearestAttackableTargetGoal(this, typeid(Villager), true, false, false), true);
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        mTargetSelector.addGoal(3, new NearestAttackableTargetGoal(this, typeid(WanderingTrader), true, false, true),
                                true);
#endif
    mTargetSelector.addGoal(3, new NearestAttackableTargetGoal(this, typeid(SnowMan), true, false, false), true);
    mTargetSelector.addGoal(3, new NearestAttackableTargetGoal(this, typeid(VillagerGolem), true, false, false), true);
    mTargetSelector.addGoal(4, new VindicatorJohnnyAttackGoal(this), true);
}
void VindicationIllager::registerAttributes()
{
    Monster::registerAttributes();
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.35f);
    getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->setBaseValue(PcUpdate114Enabled() ? 64.0 : 12.0);
    getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(24.0);
    getAttribute(SharedMonsterAttributes::ATTACK_DAMAGE)->setBaseValue(5.0);
}
void VindicationIllager::defineSynchedData()
{
    Mob::defineSynchedData();
    mEntityData->createDateItem(DATA_ILLAGER_FLAGS, (unsigned char)0);
}
EMobType VindicationIllager::getMobType()
{
    return MOB_TYPE_ILLAGER;
}
ResourceLocation* VindicationIllager::getDefaultLootTable()
{
#ifdef MINECRAFT_PC
    if (mRaidConfiguration != NULL && mRaidConfiguration->isRaider())
        return &BuiltInLootTables::VINDICATOR_RAID;
#endif
    return &BuiltInLootTables::VINDICATION_ILLAGER;
}
ResourceLocation* VindicationIllager::getDefaultGearTable()
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled() && getSharedFlag(FLAG_CAPTAIN))
        return &BuiltInLootTables::VINDICATOR_CAPTAIN_EQUIPMENT;
#endif
    return &BuiltInLootTables::VINDICATOR_GEAR;
}
#ifdef MINECRAFT_PC
void VindicationIllager::populateDefaultEquipmentSlots(const DifficultyInstance& difficulty)
{
    Mob::populateDefaultEquipmentSlots(difficulty);
    if (PcUpdate114Enabled())
        setDropChance(EquipmentSlot::HEAD, 1.0f);
}
#endif
bool VindicationIllager::isAgressive()
{
    return getIllagerFlag(1);
}
void VindicationIllager::setAggressive(bool value)
{
    setIllagerFlag(1, value);
}
void VindicationIllager::addAdditonalSaveData(CompoundTag* tag)
{
    Mob::addAdditonalSaveData(tag);
#ifdef MINECRAFT_PC
    if (mRaidConfiguration != NULL)
        mRaidConfiguration->save(tag);
#endif
    if (mJohnny)
        tag->putBoolean(JOHNNY_KEY, true);
}
int VindicationIllager::getArmPose()
{
    return isAgressive();
}
void VindicationIllager::readAdditionalSaveData(CompoundTag* tag)
{
    Mob::readAdditionalSaveData(tag);
#ifdef MINECRAFT_PC
    if (mRaidConfiguration != NULL)
        mRaidConfiguration->load(tag);
#endif
    if (tag->contains(JOHNNY_KEY, Tag::TAG_ANY_NUMERIC))
        mJohnny = tag->getBoolean(JOHNNY_KEY);
}
MobGroupData* VindicationIllager::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                                   const std::wstring& reason)
{
    MobGroupData* result = Mob::finalizeMobSpawn(difficulty, data, std::wstring(L""));
    populateDefaultEquipmentSlots(difficulty);
    populateDefaultEquipmentEnchantments(difficulty);
    return result;
}
void VindicationIllager::customServerAiStep()
{
    Mob::customServerAiStep();
    setAggressive(getTarget() != 0);
}
bool VindicationIllager::isAlliedTo(boost::shared_ptr<Entity> entity)
{
    if (Entity::isAlliedTo(entity))
        return true;
    if (eTYPE_DERIVED_FROM(EntityType::LIVING_ENTITY, entity->GetType())
        && boost::static_pointer_cast<LivingEntity>(entity)->getMobType() == MOB_TYPE_ILLAGER)
        return getTeam() == NULL && entity->getTeam() == NULL;
    return false;
}
void VindicationIllager::setCustomName(const std::wstring& name, const std::wstring& displayName, bool visible)
{
    Entity::setCustomName(name, displayName, visible);
    mJohnny = JOHNNY_KEY == name;
}
const SoundEvent* VindicationIllager::getAmbientSound()
{
    return SoundEvents::VINDICATION_ILLAGER_AMBIENT;
}
const SoundEvent* VindicationIllager::getDeathSound()
{
    return SoundEvents::VINDICATION_ILLAGER_DEATH;
}
const SoundEvent* VindicationIllager::getHurtSound(const DamageSource*)
{
    return SoundEvents::VINDICATION_ILLAGER_HURT;
}
uint64_t VindicationIllager::GetType()
{
    return EntityType::VINDICATION_ILLAGER;
}

#ifdef MINECRAFT_PC
VindicationIllager::~VindicationIllager()
{
    delete mRaidConfiguration;
}

void VindicationIllager::onLoadedFromSave()
{
    if (mRaidConfiguration != NULL)
        mRaidConfiguration->onLoaded(this);
}

bool VindicationIllager::shouldTick()
{
    return (mRaidConfiguration != NULL && mRaidConfiguration->wasLoadedAsRaider()) || AbstractIllager::shouldTick();
}

void VindicationIllager::fireEvent(const std::wstring& event)
{
    if (mRaidConfiguration != NULL && event == L"minecraft:spawn_for_raid")
        mRaidConfiguration->apply(this, &mGoalSelector, 4, 1.0f);
}

DwellerComponent* VindicationIllager::getDweller()
{
    return mRaidConfiguration != NULL ? mRaidConfiguration->getDweller() : NULL;
}

void VindicationIllager::die(const DamageSource* source)
{
    if (getSharedFlag(FLAG_CAPTAIN) && mLastHurtByPlayer != NULL && MobEffects::BAD_OMEN != NULL)
        mLastHurtByPlayer->addEffect(new MobEffectInstance(MobEffects::BAD_OMEN, 120000), boost::shared_ptr<Entity>());
    AbstractIllager::die(source);
}
#endif

bool VindicationIllager::LIVING_ENTITY_SELECTOR::apply(boost::shared_ptr<Entity> entity) const
{
    return eTYPE_DERIVED_FROM(EntityType::LIVING_ENTITY, entity->GetType())
           && boost::static_pointer_cast<LivingEntity>(entity)->attackable();
}
VindicationIllager::VindicatorJohnnyAttackGoal::VindicatorJohnnyAttackGoal(VindicationIllager* mob)
    : NearestAttackableTargetGoal(mob, typeid(LivingEntity), 0, true, true, new LIVING_ENTITY_SELECTOR(), false, true)
{
}
bool VindicationIllager::VindicatorJohnnyAttackGoal::canUse()
{
    VindicationIllager* illager = static_cast<VindicationIllager*>(mMob);
    return illager->mJohnny && NearestAttackableTargetGoal::canUse();
}
