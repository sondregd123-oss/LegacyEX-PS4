#include "game/core/Ravager.hpp"

#include <typeinfo>

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/GameRules.hpp"
#include "game/core/Mth.hpp"
#include "game/core/RiderPositionOverrides.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/entity/ai/DelayedAttackGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/HurtByTargetGoal.hpp"
#include "game/entity/ai/KnockbackRoarGoal.hpp"
#include "game/entity/ai/MountPathingGoal.hpp"
#include "game/entity/ai/NearestAttackableTargetGoal.hpp"
#include "game/entity/ai/RandomStrollGoal.hpp"
#include "game/entity/mob/AgableMob.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/network/ClientboundSetEntityMotionPacket.hpp"
#include "game/network/ServerGamePacketListenerImpl.hpp"
#include "game/server/ServerPlayer.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/biome/arrayWithLength.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/Predicate.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/RaidConfiguration.hpp"
#include "game/world/generation/Villager.hpp"
#include "game/world/generation/VillagerGolem.hpp"

class RavagerNotBabySelector : public Predicate<boost::shared_ptr<Entity> >
{
public:
    virtual bool apply(boost::shared_ptr<Entity> entity) const
    {
        if (!eTYPE_DERIVED_FROM(EntityType::AGABLE_MOB, entity->GetType()))
            return true;
        return !boost::static_pointer_cast<AgableMob>(entity)->isBaby();
    }
};

static RavagerNotBabySelector sNotBabySelector;

Ravager::Ravager(Level* level)
    : Monster(level),
      mAnimTime(0.0f),
      mAnimLast(0.0f),
      mStunTick(40),
      mRaidConfiguration(new RaidConfiguration()),
      mHostile(false),
      mRoaring(false),
      mRoarGoal(NULL)
{
    fjDerivedCtorCalls();
    setSize(1.2f, 1.9f);
    mCategories |= EntityCategory::eEntityCategory_Rideable | EntityCategory::eEntityCategory_Monster;
}

Ravager::~Ravager()
{
    for (std::vector<Goal*>::iterator it = mHostileGoals.begin(); it != mHostileGoals.end(); ++it)
        delete *it;
    for (std::vector<Goal*>::iterator it = mHostileTargets.begin(); it != mHostileTargets.end(); ++it)
        delete *it;
    delete mRoarGoal;
    delete mRaidConfiguration;
}

Entity* Ravager::create(Level* level)
{
    return new Ravager(level);
}

void Ravager::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::RAVAGER);
}

void Ravager::registerGoals()
{
    Mob::registerGoals();
    mGoalSelector.addGoal(0, new FloatGoal(this), true);

    mHostileGoals.push_back(new DelayedAttackGoal(this, 1.0, true, 90.0f, 15, 7, FLAG_DELAYED_ATTACKING,
                                                  SoundEvents::RAVAGER_ATTACK));
    mHostileGoalPriorities.push_back(4);
    mHostileGoals.push_back(new MountPathingGoal(this, 1.25f, 0.0f, true));
    mHostileGoalPriorities.push_back(5);
    mHostileGoals.push_back(new RandomStrollGoal(this, 0.4));
    mHostileGoalPriorities.push_back(6);
    mHostileGoals.push_back(new LookAtPlayerGoal(this, typeid(Player), 6.0f, 1.0f, 45, 360));
    mHostileGoalPriorities.push_back(7);
    mHostileGoals.push_back(new LookAtPlayerGoal(this, typeid(Mob), 8.0f, 1.0f, 45, 360));
    mHostileGoalPriorities.push_back(10);

    arrayWithLength<unsigned long long> ignoredTypes(4, true);
    ignoredTypes.data[0] = EntityType::EVOCATION_ILLAGER;
    ignoredTypes.data[1] = EntityType::PILLAGER;
    ignoredTypes.data[2] = EntityType::VINDICATION_ILLAGER;
    ignoredTypes.data[3] = EntityType::RAVAGER;
    mHostileTargets.push_back(new HurtByTargetGoal(this, false, ignoredTypes));
    mHostileTargetPriorities.push_back(2);
    mHostileTargets.push_back(new NearestAttackableTargetGoal(this, typeid(Player), true, false, false));
    mHostileTargetPriorities.push_back(3);
    mHostileTargets.push_back(new NearestAttackableTargetGoal(this, typeid(VillagerGolem), true, false, false));
    mHostileTargetPriorities.push_back(3);
    mHostileTargets.push_back(
        new NearestAttackableTargetGoal(this, typeid(Villager), 10, true, false, &sNotBabySelector, true, false));
    mHostileTargetPriorities.push_back(3);

    std::vector<unsigned long long> knockbackFilter;
    knockbackFilter.push_back(EntityType::RAVAGER);
    std::vector<unsigned long long> damageFilter;
    damageFilter.push_back(EntityType::EVOCATION_ILLAGER);
    damageFilter.push_back(EntityType::PILLAGER);
    damageFilter.push_back(EntityType::VINDICATION_ILLAGER);
    damageFilter.push_back(EntityType::RAVAGER);
    mRoarGoal = new KnockbackRoarGoal(this, 0.1f, 20, 10, 6, 3, 4, knockbackFilter, damageFilter,
                                      L"minecraft:end_roar");

    applyEvent(L"minecraft:entity_spawned");
}

void Ravager::registerAttributes()
{
    Monster::registerAttributes();
    getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(100.0);
    getAttribute(SharedMonsterAttributes::KNOCKBACK_RESISTANCE)->setBaseValue(0.5);
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.0);
    getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->setBaseValue(64.0);
}

void Ravager::addAdditonalSaveData(CompoundTag* tag)
{
    Monster::addAdditonalSaveData(tag);
    mRaidConfiguration->save(tag);
}

void Ravager::readAdditionalSaveData(CompoundTag* tag)
{
    Monster::readAdditionalSaveData(tag);
    mRaidConfiguration->load(tag);
    if (mHostile)
        getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.3);
}

void Ravager::onLoadedFromSave()
{
    mRaidConfiguration->onLoaded(this);
}

bool Ravager::shouldTick()
{
    return mRaidConfiguration->wasLoadedAsRaider() || Monster::shouldTick();
}

DwellerComponent* Ravager::getDweller()
{
    return mRaidConfiguration->getDweller();
}

void Ravager::addRaidConfiguration()
{
    if (mRaidConfiguration->apply(this, &mGoalSelector, 5, 1.0f))
        mGoalSelector.addGoal(6, new RandomStrollGoal(this, 1.0, 120), true);
}

void Ravager::spawnRider(unsigned long long type, const std::wstring& event, bool captain)
{
    boost::shared_ptr<Mob> rider = boost::dynamic_pointer_cast<Mob>(EntityIO::newEntity(type, mLevel));
    if (rider == NULL)
        return;
    rider->moveTo(mX, mY, mZ, mYRot, 0.0f);
    if (captain && !event.empty())
        rider->setSharedFlag(Entity::FLAG_CAPTAIN, true);
    rider->finalizeMobSpawn(mLevel->getCurrentDifficultyAt(BlockPos(rider)), NULL, L"");
    if (!mLevel->addEntity(rider))
        return;
    if (!rider->startRiding(shared_from_this()))
    {
        rider->remove();
        return;
    }
    if (!event.empty() && !captain)
        rider->fireEvent(event);
}

MobGroupData* Ravager::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                        const std::wstring& reason)
{
    MobGroupData* result = Mob::finalizeMobSpawn(difficulty, data, std::wstring(L""));
    populateDefaultEquipmentSlots(difficulty);
    populateDefaultEquipmentEnchantments(difficulty);
    return result;
}

void Ravager::fireEvent(const std::wstring& event)
{
    if (mLevel->mIsClientSide)
        return;
    if (event == L"minecraft:spawn_for_raid")
    {
        addRaidConfiguration();
    }
    else if (event == L"minecraft:spawn_for_raid_with_pillager_rider")
    {
        spawnRider(EntityType::PILLAGER, L"minecraft:spawn_for_raid", false);
        addRaidConfiguration();
    }
    else if (event == L"minecraft:spawn_for_raid_with_evoker_rider")
    {
        spawnRider(EntityType::EVOCATION_ILLAGER, L"minecraft:spawn_for_raid", false);
        addRaidConfiguration();
    }
    else if (event == L"minecraft:spawn_with_pillager_rider")
    {
        spawnRider(EntityType::PILLAGER, L"", false);
    }
    else if (event == L"minecraft:spawn_with_pillager_captain_rider")
    {
        spawnRider(EntityType::PILLAGER, L"minecraft:spawn_as_illager_captain", true);
    }
    else if (event == L"minecraft:spawn_with_vindicator_rider")
    {
        spawnRider(EntityType::VINDICATION_ILLAGER, L"", false);
    }
    else if (event == L"minecraft:spawn_with_vindicator_captain_rider")
    {
        spawnRider(EntityType::VINDICATION_ILLAGER, L"minecraft:spawn_as_illager_captain", true);
    }
    else
    {
        mPendingEvents.push_back(event);
    }
}

void Ravager::applyEvent(const std::wstring& event)
{
    if (event == L"minecraft:entity_spawned")
    {
        addHostile();
    }
    else if (event == L"minecraft:become_stunned")
    {
        setSharedFlag(FLAG_STUNNED, true);
        removeHostile();
    }
    else if (event == L"minecraft:start_roar")
    {
        if (!mRoaring)
            mGoalSelector.addGoal(1, mRoarGoal, false);
        mRoaring = true;
        setSharedFlag(FLAG_STUNNED, false);
    }
    else if (event == L"minecraft:end_roar")
    {
        addHostile();
        if (mRoaring)
            mGoalSelector.removeGoal(mRoarGoal);
        mRoaring = false;
    }
}

void Ravager::addHostile()
{
    if (mHostile)
        return;
    for (size_t i = 0; i < mHostileGoals.size(); ++i)
        mGoalSelector.addGoal(mHostileGoalPriorities[i], mHostileGoals[i], false);
    for (size_t i = 0; i < mHostileTargets.size(); ++i)
        mTargetSelector.addGoal(mHostileTargetPriorities[i], mHostileTargets[i], false);
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.3);
    mHostile = true;
}

void Ravager::removeHostile()
{
    if (!mHostile)
        return;
    for (size_t i = 0; i < mHostileGoals.size(); ++i)
        mGoalSelector.removeGoal(mHostileGoals[i]);
    for (size_t i = 0; i < mHostileTargets.size(); ++i)
        mTargetSelector.removeGoal(mHostileTargets[i]);
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.0);
    mHostile = false;
}

void Ravager::tick()
{
    Monster::tick();
    std::vector<std::wstring> events;
    events.swap(mPendingEvents);
    for (std::vector<std::wstring>::iterator it = events.begin(); it != events.end(); ++it)
        applyEvent(*it);

    if (!getSharedFlag(FLAG_STUNNED))
    {
        mStunTick = 40;
        return;
    }

    if (mStunTick-- <= 1 && !mLevel->mIsClientSide)
        applyEvent(L"minecraft:start_roar");
    if ((mStunTick & 1) != 0)
        return;

    Vec3* pos = getPos(0.0f)->add(0.0, getEyeHeight(), 0.0)->add(getLookAngle()->scale(2.0));
    double x = pos->x + (mRandom->nextFloat() * 0.02f - 0.01f);
    double z = pos->z + (mRandom->nextFloat() * 0.02f - 0.01f);
    mLevel->addParticle(PARTICLE_MOB_SPELL, x, pos->y, z, 0.498, 0.5137, 0.5725, arrayWithLength<int>());
}

void Ravager::customServerAiStep()
{
    Monster::customServerAiStep();
    if (!mLevel->getGameRules()->getBoolean(GameRules::RULE_MOBGRIEFING))
        return;

    int minX = static_cast<int>(mBoundingBox->mMinX) - 1;
    int minY = static_cast<int>(mBoundingBox->mMinY) - 1;
    int minZ = static_cast<int>(mBoundingBox->mMinZ) - 1;
    int maxX = static_cast<int>(mBoundingBox->mMaxX) + 1;
    int maxY = static_cast<int>(mBoundingBox->mMaxY) + 1;
    int maxZ = static_cast<int>(mBoundingBox->mMaxZ) + 1;
    for (int x = minX; x <= maxX; ++x)
    {
        for (int z = minZ; z <= maxZ; ++z)
        {
            for (int y = minY; y <= maxY; ++y)
            {
                BlockPos pos(x, y, z);
                const BlockState* state = mLevel->getBlockState(pos);
                if (state->getMaterial() == Material::AIR || !canBreak(state->getBlock()))
                    continue;
                mLevel->removeBlock(pos);
                state->getBlock()->spawnResources(mLevel, pos, state, 1);
            }
        }
    }
}

void Ravager::blockedByShield(boost::shared_ptr<LivingEntity> blocker)
{
    float strength = 1.5f;
    if (mRandom->nextBoolean())
    {
        playSound(SoundEvents::RAVAGER_STUNNED, 1.0f, 1.0f);
        fireEvent(L"minecraft:become_stunned");
        strength = 0.75f;
    }

    blocker->knockback(shared_from_this(), strength, mX - blocker->mX, mZ - blocker->mZ);
    if (blocker->GetType() == EntityType::SERVER_PLAYER)
    {
        boost::static_pointer_cast<ServerPlayer>(blocker)->mConnection->send(
            boost::shared_ptr<Packet>(new ClientboundSetEntityMotionPacket(blocker)));
    }
}

bool Ravager::doHurtTarget(boost::shared_ptr<Entity> target)
{
    DamageSource* source = DamageSource::CreateMobAttack(boost::static_pointer_cast<Mob>(shared_from_this()));
    bool hurt = target->hurt(source, 12.0f);
    delete source;
    return hurt;
}

void Ravager::positionRider(const boost::shared_ptr<Entity>& passenger)
{
    if (!hasPassenger(passenger))
        return;
    if (eTYPE_DERIVED_FROM(EntityType::MOB, passenger->GetType()))
        mYBodyRot = boost::static_pointer_cast<Mob>(passenger)->mYBodyRot;
    if (RiderPositionOverrides::OverridePosition(shared_from_this(), passenger))
        return;

    float yBodyRot = mYBodyRot * Mth::DEG_TO_RAD;
    passenger->setPos(mX + Mth::sin(yBodyRot) * 0.3f, mY + getRideHeight() + passenger->getRidingHeight(),
                      mZ - Mth::cos(yBodyRot) * 0.3f);
}

double Ravager::getRideHeight()
{
    return mBbHeight * 0.75 + 0.2;
}

bool Ravager::canAddPassenger(boost::shared_ptr<Entity> passenger)
{
    unsigned long long type = passenger->GetType();
    if (type != EntityType::PILLAGER && type != EntityType::VINDICATION_ILLAGER
        && type != EntityType::EVOCATION_ILLAGER)
        return false;
    return Monster::canAddPassenger(passenger);
}

void Ravager::playStepSound(const BlockPos& pos, Block* block)
{
    playSound(SoundEvents::RAVAGER_STEP, 0.15f, 1.0f);
}

bool Ravager::canBreak(Block* block)
{
    return block == Blocks::bamboo || block == Blocks::bamboo_sapling || block == Blocks::beetroots
           || block == Blocks::brown_mushroom || block == Blocks::carrots || block == Blocks::carved_pumpkin
           || block == Blocks::chorus_flower || block == Blocks::chorus_plant || block == Blocks::deadbush
           || block == Blocks::double_plant || block == Blocks::leaves || block == Blocks::leaves2
           || block == Blocks::lit_pumpkin || block == Blocks::melon_block || block == Blocks::melon_stem
           || block == Blocks::potatoes || block == Blocks::pumpkin || block == Blocks::pumpkin_stem
           || block == Blocks::red_flower || block == Blocks::red_mushroom || block == Blocks::reeds
           || block == Blocks::sapling || block == Blocks::snow_layer || block == Blocks::sweet_berry_bush
           || block == Blocks::tallgrass || block == Blocks::vine || block == Blocks::waterlily
           || block == Blocks::wheat || block == Blocks::yellow_flower;
}

ResourceLocation* Ravager::getDefaultLootTable()
{
    return &BuiltInLootTables::RAVAGER;
}

ResourceLocation* Ravager::getDefaultGearTable()
{
    return NULL;
}

const SoundEvent* Ravager::getAmbientSound()
{
    return SoundEvents::RAVAGER_AMBIENT;
}

const SoundEvent* Ravager::getHurtSound(const DamageSource*)
{
    return SoundEvents::RAVAGER_HURT;
}

const SoundEvent* Ravager::getDeathSound()
{
    return SoundEvents::RAVAGER_DEATH;
}

uint64_t Ravager::GetType()
{
    return EntityType::RAVAGER;
}
