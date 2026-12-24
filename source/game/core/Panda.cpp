#include "game/core/Panda.hpp"

#include <typeinfo>
#include <vector>

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/Difficulty.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/EquipmentSlot.hpp"
#include "game/core/Mth.hpp"
#include "game/core/StringIds.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/entity/ai/AvoidEntityGoal.hpp"
#include "game/entity/ai/BreedGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/FollowParentGoal.hpp"
#include "game/entity/ai/LayDownGoal.hpp"
#include "game/entity/ai/PathNavigation.hpp"
#include "game/entity/ai/RandomLookAroundGoal.hpp"
#include "game/entity/ai/RandomSitGoal.hpp"
#include "game/entity/ai/RollGoal.hpp"
#include "game/entity/ai/ScaredGoal.hpp"
#include "game/entity/ai/SnackGoal.hpp"
#include "game/entity/ai/SneezeGoal.hpp"
#include "game/entity/ai/TemptGoal.hpp"
#include "game/entity/ai/WaterAvoidingRandomStrollGoal.hpp"
#include "game/entity/mob/AgableMob.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/entity/mob/EntityDataSerializers.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/not_null_ptr.hpp"
#include "game/ui/EntityTooltipDataHolder.hpp"
#include "game/util/Random.hpp"
#include "game/util/Vec3.hpp"
#include "game/world/Level.hpp"
#include "game/world/biome/arrayWithLength.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/Predicate.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/world/generation/Player.hpp"

const EntityDataAccessor<int>* Panda::DATA_VARIANT = NULL;
const EntityDataAccessor<float>* Panda::DATA_SIT_AMOUNT = NULL;
const EntityDataAccessor<float>* Panda::DATA_SIT_AMOUNT_O = NULL;
const EntityDataAccessor<int>* Panda::DATA_EAT_COUNTER = NULL;
const EntityDataAccessor<float>* Panda::DATA_LIE_ON_BACK_AMOUNT = NULL;
const EntityDataAccessor<float>* Panda::DATA_LIE_ON_BACK_AMOUNT_O = NULL;

static const unsigned char SNEEZE_EVENT = 41;

static const int GENE_ALLELE_MIN = 0;
static const int GENE_ALLELE_MAX = 15;
static const float GENE_MUTATION_RATE = 0.03125f;

struct PandaGeneVariant
{
    int mMainMin;
    int mMainMax;
    int mHiddenMin;
    int mHiddenMax;
    int mEitherMin;
    int mEitherMax;
    int mBothMin;
    int mBothMax;
    const wchar_t* mEvent;
};

static const PandaGeneVariant PANDA_GENE_VARIANTS[] = {
    {0, 0, -1, -1, -1, -1, -1, -1, L"minecraft:panda_lazy"},
    {1, 1, -1, -1, -1, -1, -1, -1, L"minecraft:panda_worried"},
    {2, 2, -1, -1, -1, -1, -1, -1, L"minecraft:panda_playful"},
    {3, 3, -1, -1, -1, -1, -1, -1, L"minecraft:panda_aggressive"},
    {-1, -1, -1, -1, -1, -1, 4, 7, L"minecraft:panda_weak"},
    {-1, -1, -1, -1, -1, -1, 8, 9, L"minecraft:panda_brown"},
};

static int rollAllele(Random* random)
{
    if (GENE_ALLELE_MAX <= GENE_ALLELE_MIN)
        return GENE_ALLELE_MIN;
    return GENE_ALLELE_MIN + random->nextInt(GENE_ALLELE_MAX - GENE_ALLELE_MIN);
}

static bool inRange(int min, int max, int value)
{
    return min <= value && value <= max;
}

static bool variantMatches(const PandaGeneVariant& variant, int mainAllele, int hiddenAllele)
{
    bool anySet = false;
    if (variant.mMainMin >= 0 && variant.mMainMax >= 0)
    {
        if (!inRange(variant.mMainMin, variant.mMainMax, mainAllele))
            return false;
        anySet = true;
    }
    if (variant.mHiddenMin >= 0 && variant.mHiddenMax >= 0)
    {
        if (!inRange(variant.mHiddenMin, variant.mHiddenMax, hiddenAllele))
            return false;
        anySet = true;
    }
    if (variant.mEitherMin >= 0 && variant.mEitherMax >= 0)
    {
        anySet = true;
        if (!inRange(variant.mEitherMin, variant.mEitherMax, mainAllele)
            && !inRange(variant.mEitherMin, variant.mEitherMax, hiddenAllele))
            return false;
    }
    if (variant.mBothMin >= 0 && variant.mBothMax >= 0)
    {
        return inRange(variant.mBothMin, variant.mBothMax, mainAllele)
               && inRange(variant.mBothMin, variant.mBothMax, hiddenAllele);
    }
    return anySet;
}

class PandaAvoidSelector : public Predicate<boost::shared_ptr<Entity> >
{
public:
    virtual bool apply(boost::shared_ptr<Entity> entity) const
    {
        if (Entity::instanceof(entity, EntityType::PLAYER))
        {
            boost::shared_ptr<LivingEntity> living = boost::static_pointer_cast<LivingEntity>(entity);
            return living->getMainHandItem()->getItem() != Items::bamboo;
        }
        return entity->GetType() != EntityType::PANDA;
    }
};

static Item* PANDA_TEMPT_ITEMS[1];
static Item* PANDA_SNACK_ITEMS[2];

Panda::Panda(Level* level, bool newSpawn)
    : Animal(level),
      mPanicSpeed(1.25f),
      mLazyPanicSpeed(2.5f),
      mRollAmount(0.0f),
      mRollAmountO(0.0f),
      mRollCounter(0),
      mSneezeCounter(0),
      mSitTransitionEnded(false),
      mSitTransitioning(false),
      mAgeGroupDirty(false),
      mPanicGoal(NULL),
      mLazyPanicGoal(NULL),
      mWeakSneezeGoal(NULL),
      mFollowParentGoal(NULL),
      mBabySneezeGoal(NULL),
      mPlayfulRollGoal(NULL),
      mBabyRollGoal(NULL),
      mLayDownGoal(NULL),
      mLazySitGoal(NULL),
      mLazySnackGoal(NULL),
      mBreedGoal(NULL),
      mMeleeAttackGoal(NULL),
      mScaredGoal(NULL),
      mAvoidPlayersGoal(NULL)
{
    fjDerivedCtorCalls();
    setSharedFlag(FLAG_EATING, false);
    setSize(1.7f, 1.5f);
    if (newSpawn)
        rollGenes();
    mAgeGroupDirty = true;
}

Panda::~Panda()
{
    for (std::vector<Goal*>::iterator it = mOwnedGoals.begin(); it != mOwnedGoals.end(); ++it)
        delete *it;
}

Entity* Panda::create(Level* level)
{
    return new Panda(level, true);
}

void Panda::staticCtor()
{
    DATA_VARIANT = SynchedEntityData::defineId<int>(EntityType::PANDA, EntityType::ANIMAL, EntityDataSerializers::INT);
    DATA_SIT_AMOUNT = SynchedEntityData::defineId<float>(EntityType::PANDA, EntityType::ANIMAL,
                                                         EntityDataSerializers::FLOAT);
    DATA_SIT_AMOUNT_O = SynchedEntityData::defineId<float>(EntityType::PANDA, EntityType::ANIMAL,
                                                           EntityDataSerializers::FLOAT);
    DATA_EAT_COUNTER = SynchedEntityData::defineId<int>(EntityType::PANDA, EntityType::ANIMAL,
                                                        EntityDataSerializers::INT);
    DATA_LIE_ON_BACK_AMOUNT = SynchedEntityData::defineId<float>(EntityType::PANDA, EntityType::ANIMAL,
                                                                 EntityDataSerializers::FLOAT);
    DATA_LIE_ON_BACK_AMOUNT_O = SynchedEntityData::defineId<float>(EntityType::PANDA, EntityType::ANIMAL,
                                                                   EntityDataSerializers::FLOAT);
}

void Panda::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::PANDA);
}

int Panda::getVariant()
{
    return mEntityData->get(DATA_VARIANT);
}

void Panda::setVariant(int variant)
{
    if (!mLevel->mIsClientSide)
        mEntityData->set(DATA_VARIANT, variant, true);

    if (variant == VARIANT_WEAK)
    {
        getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(10.0);
        setHealth(10.0f);
    }
    else if (variant == VARIANT_LAZY)
    {
        getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.07);
    }
}

int Panda::getEatCounter()
{
    return mEntityData->get(DATA_EAT_COUNTER);
}

void Panda::setEatCounter(int eatCounter)
{
    mEntityData->set(DATA_EAT_COUNTER, eatCounter, true);
}

int Panda::getRollCounter()
{
    return mRollCounter;
}

int Panda::getSneezeCounter()
{
    return mSneezeCounter;
}

float Panda::getSitAmount(float partialTicks)
{
    float sitAmountO = Mth::clamp(mEntityData->get(DATA_SIT_AMOUNT_O), 0.0f, 1.0f);
    float sitAmount = Mth::clamp(mEntityData->get(DATA_SIT_AMOUNT), 0.0f, 1.0f);
    return sitAmount * partialTicks + (1.0f - partialTicks) * sitAmountO;
}

float Panda::getLieOnBackAmount(float partialTicks)
{
    float lieAmountO = Mth::clamp(mEntityData->get(DATA_LIE_ON_BACK_AMOUNT_O), 0.0f, 1.0f);
    float lieAmount = Mth::clamp(mEntityData->get(DATA_LIE_ON_BACK_AMOUNT), 0.0f, 1.0f);
    return lieAmount * partialTicks + (1.0f - partialTicks) * lieAmountO;
}

float Panda::getRollAmount(float partialTicks)
{
    return mRollAmountO + (mRollAmount - mRollAmountO) * partialTicks;
}

void Panda::addGoalGroup(const std::wstring& name, int variant, const std::vector<std::pair<Goal*, int> >& add,
                         const std::vector<Goal*>& remove)
{
    GoalGroup group;
    group.mName = name;
    group.mVariant = variant;
    group.mAdd = add;
    group.mRemove = remove;
    mGoalGroups.push_back(group);
}

void Panda::triggerGroup(const std::wstring& name)
{
    for (std::vector<GoalGroup>::iterator group = mGoalGroups.begin(); group != mGoalGroups.end(); ++group)
    {
        if (group->mName != name)
            continue;

        if (group->mVariant >= 0)
            setVariant(group->mVariant);
        for (std::vector<Goal*>::iterator it = group->mRemove.begin(); it != group->mRemove.end(); ++it)
            mGoalSelector.removeGoal(*it);
        for (std::vector<std::pair<Goal*, int> >::iterator it = group->mAdd.begin(); it != group->mAdd.end(); ++it)
            mGoalSelector.addGoal(it->second, it->first, false);
        return;
    }
}

void Panda::rollGenes()
{
    if (mGenes.empty())
    {
        Gene gene;
        gene.mMainAllele = rollAllele(mLevel->mRandom);
        gene.mHiddenAllele = rollAllele(mLevel->mRandom);
        mGenes.push_back(gene);
    }
    applyGenes();
}

void Panda::inheritGenes(Panda* parentA, Panda* parentB)
{
    Random* random = mLevel->mRandom;
    Gene fromA;
    Gene fromB;

    if (parentA != NULL && !parentA->mGenes.empty()
        && inRange(GENE_ALLELE_MIN, GENE_ALLELE_MAX, parentA->mGenes[0].mMainAllele)
        && inRange(GENE_ALLELE_MIN, GENE_ALLELE_MAX, parentA->mGenes[0].mHiddenAllele))
    {
        fromA = parentA->mGenes[0];
    }
    else
    {
        fromA.mMainAllele = rollAllele(random);
        fromA.mHiddenAllele = rollAllele(random);
    }

    if (parentB != NULL && !parentB->mGenes.empty()
        && inRange(GENE_ALLELE_MIN, GENE_ALLELE_MAX, parentB->mGenes[0].mMainAllele)
        && inRange(GENE_ALLELE_MIN, GENE_ALLELE_MAX, parentB->mGenes[0].mHiddenAllele))
    {
        fromB = parentB->mGenes[0];
    }
    else
    {
        fromB.mMainAllele = rollAllele(random);
        fromB.mHiddenAllele = rollAllele(random);
    }

    Gene* first = &fromA;
    Gene* second = &fromB;
    if (random->nextBoolean())
    {
        first = &fromB;
        second = &fromA;
    }

    Gene child;
    child.mMainAllele = random->nextBoolean() ? second->mMainAllele : second->mHiddenAllele;
    child.mHiddenAllele = random->nextBoolean() ? first->mMainAllele : first->mHiddenAllele;
    if (Mth::nextFloat(random, 0.0f, 1.0f) <= GENE_MUTATION_RATE)
        child.mMainAllele = rollAllele(random);
    if (Mth::nextFloat(random, 0.0f, 1.0f) <= GENE_MUTATION_RATE)
        child.mHiddenAllele = rollAllele(random);

    mGenes.clear();
    mGenes.push_back(child);
    applyGenes();
}

void Panda::applyGenes()
{
    if (mLevel->mIsClientSide)
        return;

    triggerGroup(L"default_genetics");
    if (mGenes.empty())
        return;

    const Gene& gene = mGenes[0];
    for (unsigned int i = 0; i < sizeof(PANDA_GENE_VARIANTS) / sizeof(PANDA_GENE_VARIANTS[0]); ++i)
    {
        if (variantMatches(PANDA_GENE_VARIANTS[i], gene.mMainAllele, gene.mHiddenAllele))
            triggerGroup(PANDA_GENE_VARIANTS[i].mEvent);
    }
}

void Panda::updateSitAmount()
{
    float sitAmount = mEntityData->get(DATA_SIT_AMOUNT);
    mEntityData->set(DATA_SIT_AMOUNT_O, sitAmount, true);

    if (!getSharedFlag(FLAG_SITTING))
    {
        sitAmount = sitAmount + 0.15f > 0.0f ? sitAmount + 0.15f : 0.0f;
        if (sitAmount >= 1.0f)
            setSharedFlag(FLAG_SITTING, true);
    }
    else
    {
        sitAmount = sitAmount - 0.19f < 1.0f ? sitAmount - 0.19f : 1.0f;
        if (sitAmount <= 0.0f)
            setSharedFlag(FLAG_SITTING, false);
    }

    mEntityData->set(DATA_SIT_AMOUNT, sitAmount, true);
}

void Panda::stopSitTransition(bool keepTransition)
{
    float sitAmount = Mth::clamp(mEntityData->get(DATA_SIT_AMOUNT), 0.0f, 1.0f);
    if (sitAmount > 0.0f && sitAmount < 1.0f && !keepTransition)
    {
        setSharedFlag(FLAG_SITTING, false);
        mEntityData->set(DATA_SIT_AMOUNT_O, 0.0f, true);
        mEntityData->set(DATA_SIT_AMOUNT, 0.0f, true);
    }
    setSharedFlag(FLAG_TRANSITION_SITTING, keepTransition);
}

void Panda::updateLieOnBackAmount()
{
    float lieAmount = mEntityData->get(DATA_LIE_ON_BACK_AMOUNT);
    mEntityData->set(DATA_LIE_ON_BACK_AMOUNT_O, lieAmount, true);

    if (!getSharedFlag(FLAG_LAYING_DOWN))
        lieAmount = lieAmount - 0.19f > 0.0f ? lieAmount - 0.19f : 0.0f;
    else
        lieAmount = lieAmount + 0.15f < 1.0f ? lieAmount + 0.15f : 1.0f;

    mEntityData->set(DATA_LIE_ON_BACK_AMOUNT, lieAmount, true);
}

void Panda::refreshAgeGroup()
{
    mAgeGroupDirty = false;
    if (isBaby())
    {
        triggerGroup(L"minecraft:panda_baby");
    }
    else
    {
        triggerGroup(L"minecraft:panda_adult");
        setCanPickUpLoot(true);
    }
}

void Panda::tick()
{
    Animal::tick();

    if (getSharedFlag(FLAG_TRANSITION_SITTING))
    {
        getNavigation()->stop();
        mSitTransitioning = true;
        updateSitAmount();
        float sitAmount = Mth::clamp(mEntityData->get(DATA_SIT_AMOUNT), 0.0f, 1.0f);
        if (sitAmount >= 1.0f || sitAmount <= 0.0f)
        {
            stopSitTransition(false);
            mSitTransitioning = false;
            mSitTransitionEnded = true;
        }
    }
    else if (mSitTransitionEnded)
    {
        mSitTransitionEnded = false;
        mEntityData->set(DATA_SIT_AMOUNT_O, mEntityData->get(DATA_SIT_AMOUNT), true);
    }

    updateLieOnBackAmount();

    mSneezeCounter = getSharedFlag(FLAG_SNEEZING) ? mSneezeCounter + 1 : 0;

    mRollAmountO = mRollAmount;
    if (getSharedFlag(FLAG_ROLLING))
    {
        mRollAmount = mRollAmount + 0.15f < 1.0f ? mRollAmount + 0.15f : 1.0f;
        mRollCounter++;
    }
    else
    {
        mRollAmount = mRollAmount - 0.19f > 0.0f ? mRollAmount - 0.19f : 0.0f;
        mRollCounter = 0;
    }

    if (mAgeGroupDirty)
        refreshAgeGroup();
}

void Panda::registerGoals()
{
    PANDA_TEMPT_ITEMS[0] = Items::bamboo;
    PANDA_SNACK_ITEMS[0] = Items::bamboo;
    PANDA_SNACK_ITEMS[1] = Items::cake;

    mPanicGoal = new PandaPanicGoal(this, mPanicSpeed);
    mLazyPanicGoal = new PandaPanicGoal(this, mLazyPanicSpeed);
    mWeakSneezeGoal = new SneezeGoal(this, 1.0f, 0.002f, 0.001f, 1.0f, 10.0f, &BuiltInLootTables::PANDA_SNEEZE,
                                     SoundEvents::PANDA_SNEEZE, SoundEvents::PANDA_PRE_SNEEZE, EntityType::PANDA);
    mBabySneezeGoal = new SneezeGoal(this, 1.0f, 0.0001666f, 0.001f, 1.0f, 10.0f, &BuiltInLootTables::PANDA_SNEEZE,
                                     SoundEvents::PANDA_SNEEZE, SoundEvents::PANDA_PRE_SNEEZE, EntityType::PANDA);
    mFollowParentGoal = new FollowParentGoal(this, 1.1);
    mBabyRollGoal = new RollGoal(this, 0.0016f);
    mPlayfulRollGoal = new RollGoal(this, 0.013f);
    mLayDownGoal = new LayDownGoal(this, 400, 2000);
    mLazySitGoal = new RandomSitGoal(this, 0.2f, 0.2f, 25, 15);
    mLazySnackGoal = new SnackGoal(this, PANDA_SNACK_ITEMS, 2, 17.5f, 10.0f, 0.0011f);
    mBreedGoal = new BreedGoal(this, 1.0);
    mMeleeAttackGoal = new PandaMeleeAttackGoal(this, 1.2000000476837158, true);
    mScaredGoal = new ScaredGoal(this, 20);
    mAvoidPlayersGoal = new AvoidEntityGoal(this, typeid(LivingEntity), new PandaAvoidSelector(), 16.0f, 1.0, 1.5);

    Goal* owned[] = {mPanicGoal,       mLazyPanicGoal, mWeakSneezeGoal, mBabySneezeGoal, mFollowParentGoal,
                     mBabyRollGoal,    mPlayfulRollGoal, mLayDownGoal,  mLazySitGoal,    mLazySnackGoal,
                     mBreedGoal,       mMeleeAttackGoal, mScaredGoal,   mAvoidPlayersGoal};
    mOwnedGoals.assign(owned, owned + sizeof(owned) / sizeof(owned[0]));

    mGoalSelector.addGoal(0, new FloatGoal(this), true);
    mGoalSelector.addGoal(1, mPanicGoal, false);
    mGoalSelector.addGoal(1, new SnackGoal(this, PANDA_SNACK_ITEMS, 2, 20.0f, 22.5f, 0.001334f), true);
    mGoalSelector.addGoal(4, new TemptGoal(this, 1.25, arrayWithLength<Item*>(PANDA_TEMPT_ITEMS, 1), false,
                                           arrayWithLength<int>()),
                          true);
    mGoalSelector.addGoal(5, new RandomSitGoal(this, 0.1f, 0.3f, 30, 10), true);
    mGoalSelector.addGoal(8, new LookAtPlayerGoal(this, typeid(Player), 6.0f, 0.02f), true);
    mGoalSelector.addGoal(9, new RandomLookAroundGoal(this), true);
    mGoalSelector.addGoal(14, new WaterAvoidingRandomStrollGoal(this, 0.8), true);
    mTargetSelector.addGoal(1, new PandaHurtByOtherGoal(this), true);

    std::vector<std::pair<Goal*, int> > add;
    std::vector<Goal*> remove;

    add.push_back(std::make_pair(mBabySneezeGoal, 7));
    add.push_back(std::make_pair(mBabyRollGoal, 12));
    add.push_back(std::make_pair(mFollowParentGoal, 13));
    addGoalGroup(L"minecraft:panda_baby", -1, add, remove);

    add.clear();
    add.push_back(std::make_pair(mBreedGoal, 3));
    remove.push_back(mBabySneezeGoal);
    remove.push_back(mBabyRollGoal);
    remove.push_back(mFollowParentGoal);
    remove.push_back(mWeakSneezeGoal);
    addGoalGroup(L"minecraft:panda_adult", -1, add, remove);

    add.clear();
    remove.clear();
    add.push_back(std::make_pair(mPanicGoal, 1));
    remove.push_back(mLayDownGoal);
    remove.push_back(mLazySitGoal);
    remove.push_back(mLazySnackGoal);
    remove.push_back(mScaredGoal);
    remove.push_back(mAvoidPlayersGoal);
    remove.push_back(mPlayfulRollGoal);
    remove.push_back(mWeakSneezeGoal);
    remove.push_back(mLazyPanicGoal);
    addGoalGroup(L"default_genetics", VARIANT_NORMAL, add, remove);

    add.clear();
    remove.clear();
    add.push_back(std::make_pair(mLayDownGoal, 5));
    add.push_back(std::make_pair(mLazySitGoal, 6));
    add.push_back(std::make_pair(mLazySnackGoal, 3));
    add.push_back(std::make_pair(mLazyPanicGoal, 1));
    remove.push_back(mPanicGoal);
    addGoalGroup(L"minecraft:panda_lazy", VARIANT_LAZY, add, remove);

    add.clear();
    remove.clear();
    add.push_back(std::make_pair(mScaredGoal, 1));
    add.push_back(std::make_pair(mAvoidPlayersGoal, 5));
    addGoalGroup(L"minecraft:panda_worried", VARIANT_WORRIED, add, remove);

    add.clear();
    add.push_back(std::make_pair(mPlayfulRollGoal, 12));
    addGoalGroup(L"minecraft:panda_playful", VARIANT_PLAYFUL, add, remove);

    add.clear();
    addGoalGroup(L"minecraft:panda_brown", VARIANT_BROWN, add, remove);

    add.push_back(std::make_pair(mWeakSneezeGoal, 7));
    addGoalGroup(L"minecraft:panda_weak", VARIANT_WEAK, add, remove);

    add.clear();
    addGoalGroup(L"minecraft:panda_aggressive", VARIANT_AGGRESSIVE, add, remove);

    add.push_back(std::make_pair(mMeleeAttackGoal, 2));
    addGoalGroup(L"minecraft:become_angry", -1, add, remove);

    add.clear();
    remove.push_back(mMeleeAttackGoal);
    addGoalGroup(L"minecraft:on_calm", -1, add, remove);
}

void Panda::defineSynchedData()
{
    Animal::defineSynchedData();
    mEntityData->createDateItem(DATA_VARIANT, 0);
    mEntityData->createDateItem(DATA_SIT_AMOUNT, 0.0f);
    mEntityData->createDateItem(DATA_SIT_AMOUNT_O, 0.0f);
    mEntityData->createDateItem(DATA_EAT_COUNTER, 0);
    mEntityData->createDateItem(DATA_LIE_ON_BACK_AMOUNT, 0.0f);
    mEntityData->createDateItem(DATA_LIE_ON_BACK_AMOUNT_O, 0.0f);
}

void Panda::registerAttributes()
{
    Animal::registerAttributes();
    getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(20.0);
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.15);
    getAttributes()->registerAttribute(SharedMonsterAttributes::ATTACK_DAMAGE);
    getAttribute(SharedMonsterAttributes::ATTACK_DAMAGE)->setBaseValue(6.0);
}

void Panda::addAdditonalSaveData(CompoundTag* tag)
{
    Animal::addAdditonalSaveData(tag);
    tag->putInt(L"Variant", getVariant());

    ListTag* genes = new ListTag();
    for (std::vector<Gene>::iterator it = mGenes.begin(); it != mGenes.end(); ++it)
    {
        CompoundTag* geneTag = new CompoundTag();
        geneTag->putInt(L"MainAllele", it->mMainAllele);
        geneTag->putInt(L"HiddenAllele", it->mHiddenAllele);
        genes->add(geneTag);
    }
    tag->put(L"GeneArray", genes);
}

void Panda::readAdditionalSaveData(CompoundTag* tag)
{
    Animal::readAdditionalSaveData(tag);
    setVariant(tag->getInt(L"Variant"));

    if (tag->contains(L"GeneArray"))
    {
        mGenes.clear();
        ListTag* genes = tag->getList(L"GeneArray", 10);
        for (int i = 0; i < genes->size(); ++i)
        {
            CompoundTag* geneTag = genes->getCompound(i);
            Gene gene;
            gene.mMainAllele = geneTag->getInt(L"MainAllele");
            gene.mHiddenAllele = geneTag->getInt(L"HiddenAllele");
            mGenes.push_back(gene);
        }
    }
    mAgeGroupDirty = true;
}

bool Panda::hurt(const DamageSource* source, float damage)
{
    triggerGroup(L"minecraft:become_angry");
    getNavigation()->stop();
    return Animal::hurt(source, damage);
}

bool Panda::doHurtTarget(boost::shared_ptr<Entity> target)
{
    EntityDamageSource* source = DamageSource::CreateMobAttack(boost::dynamic_pointer_cast<Mob>(shared_from_this()));
    bool hurtTarget = target->hurt(
        source, static_cast<float>(getAttribute(SharedMonsterAttributes::ATTACK_DAMAGE)->getValue()));
    delete source;
    if (hurtTarget)
        doEnchantDamageEffects(boost::dynamic_pointer_cast<LivingEntity>(shared_from_this()), target);
    return hurtTarget;
}

bool Panda::hasBambooNearby()
{
    BlockPos centre(mX, mY, mZ);
    int found = 0;
    for (int x = centre.x - 5; x <= centre.x + 5; ++x)
    {
        for (int y = centre.y - 5; y <= centre.y + 5; ++y)
        {
            for (int z = centre.z - 5; z <= centre.z + 5; ++z)
            {
                if (mLevel->getBlockState(BlockPos(x, y, z))->getBlock() == Blocks::bamboo && ++found >= 8)
                    return true;
            }
        }
    }
    return false;
}

bool Panda::mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
{
    not_null_ptr<ItemInstance> item = player->getItemInHand(hand);

    if (isBaby())
    {
        if (AgeUpBaby(player, item))
            return true;
        return Animal::mobInteract(player, hand);
    }

    if (!item->isEmpty() && isFood(item) && getInLoveValue() <= 0 && !isBreedCoolingDown())
    {
        if (!hasBambooNearby())
        {
            playSound(SoundEvents::PANDA_CANT_BREED,
                      1.0f, (mRandom->nextFloat() - mRandom->nextFloat()) * 0.2f + 1.0f);
        }
        else if (!mLevel->mIsClientSide && !mLevel->canCreateMore(EntityType::PANDA, Level::eSpawnType_Breed))
        {
            player->displayClientMessage(MESSAGE_MOB_LIMIT, true);
        }
        else
        {
            if (!mLevel->mIsClientSide)
            {
                mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::EAT_ITEM_PARTICLES,
                                             Item::getId(item->getItem()));
                setInLove(player);
                getNavigation()->stop();
                if (!player->mAbilities.mInstabuild)
                    item->shrink(1);
            }
            return true;
        }
    }

    if (item->getItem() == Items::bamboo || item->getItem() == Items::cake)
    {
        if (getItemSlot(EquipmentSlot::MAINHAND)->isEmpty())
        {
            if (!mLevel->mIsClientSide)
            {
                getNavigation()->stop();
                triggerGroup(L"minecraft:on_calm");
                setItemSlot(EquipmentSlot::MAINHAND,
                            not_null_ptr<ItemInstance>(new ItemInstance(item->getItem(), 1, item->getAuxValue())));
                if (!player->mAbilities.mInstabuild)
                    item->shrink(1);
            }
            return true;
        }
    }

    return Animal::mobInteract(player, hand);
}

void Panda::pickUpItem(boost::shared_ptr<ItemEntity> itemEntity)
{
    not_null_ptr<ItemInstance> item = itemEntity->getItem();
    const EquipmentSlot* slot = getEquipmentSlotForItem(item);
    if (!getItemSlot(slot)->isEmpty())
        return;
    if (item->getItem() != Items::bamboo && item->getItem() != Items::cake)
        return;

    setItemSlot(slot, item);
    setDropChance(slot, 2.0f);
    setPersistenceRequired(true);
    take(itemEntity, item->getCount());
    itemEntity->remove();
}

void Panda::handleEntityEvent(unsigned char event, int data)
{
    if (event != SNEEZE_EVENT)
    {
        Animal::handleEntityEvent(event, data);
        return;
    }

    float yBodyRot = mYBodyRot * Mth::DEG_TO_RAD;
    double reach = static_cast<double>(mBbWidth + 1.0f) * 0.5;
    mLevel->addParticle(PARTICLE_SNEEZE, mX - reach * Mth::sin(yBodyRot), mY + getEyeHeight() - 0.1,
                        mZ + reach * Mth::cos(yBodyRot), 0.0, 0.0, 0.0, arrayWithLength<int>());
}

void Panda::spawnEatParticles(const ItemInstance& itemInstance, int count)
{
    for (int i = 0; i < count; ++i)
    {
        Vec3* velocity = Vec3::newTemp((mRandom->nextDouble() - 0.5) * 0.1, mRandom->nextDouble() * 0.1 + 0.1, 0.0);
        velocity = velocity->xRot(-(mXRot * Mth::DEG_TO_RAD));
        velocity = velocity->yRot(-(mYBodyRot * Mth::DEG_TO_RAD));
        velocity->y = velocity->y + 0.05;

        double offsetX = (mRandom->nextDouble() - 0.5) * 0.3;
        double offsetY = -0.3 - mRandom->nextDouble() * 0.6;
        Vec3* offset = Vec3::newTemp(offsetX, offsetY, 0.6);
        offset = offset->xRot(-(mXRot * Mth::DEG_TO_RAD));
        offset = offset->yRot(-(mYBodyRot * Mth::DEG_TO_RAD));
        offset = offset->add(mX, mY + static_cast<double>(getEyeHeight()) + 1.0, mZ);

        int itemId = Item::getId(itemInstance.getItem());
        arrayWithLength<int> particleData(&itemId, 1);

        mLevel->addParticle(PARTICLE_ICON_CRACK, offset->x, offset->y, offset->z, velocity->x, velocity->y, velocity->z,
                            particleData);
    }

    mLevel->playLocalSound(mX, mY, mZ, getEatingSound(), SoundSource::eSoundSource_Neutral, 1.0f, 1.0f, false, 16.0f);
}

boost::shared_ptr<AgableMob> Panda::getBreedOffspring(boost::shared_ptr<AgableMob> partner)
{
    boost::shared_ptr<Panda> offspring(new Panda(mLevel, false));
    offspring->inheritGenes(this, dynamic_cast<Panda*>(partner.get()));
    return offspring;
}

bool Panda::isFood(const not_null_ptr<ItemInstance>& item)
{
    return item->getItem() == Items::bamboo;
}

void Panda::grewUp()
{
    Animal::grewUp();
    mAgeGroupDirty = true;
}

bool Panda::canBeLeashed(const boost::shared_ptr<Player>&)
{
    return false;
}

int Panda::getExperienceReward(boost::shared_ptr<Player>)
{
    if (mLastHurtByPlayerTime > 0 && !isBaby())
        return 1 + mLevel->mRandom->nextInt(3);
    return 0;
}

double Panda::getRideHeight()
{
    return static_cast<double>(mBbHeight) * 0.67;
}

float Panda::getWaterSlowDown()
{
    return 0.98f;
}

const SoundEvent* Panda::getAmbientSound()
{
    int variant = getVariant();
    if (variant == VARIANT_WORRIED)
        return SoundEvents::PANDA_WORRIED_AMBIENT;
    if (variant == VARIANT_AGGRESSIVE)
        return SoundEvents::PANDA_AGGRESSIVE_AMBIENT;
    if (isBaby())
        return SoundEvents::PANDA_BABY_AMBIENT;
    return SoundEvents::PANDA_AMBIENT;
}

const SoundEvent* Panda::getHurtSound(const DamageSource*)
{
    return SoundEvents::PANDA_HURT;
}

const SoundEvent* Panda::getDeathSound()
{
    return SoundEvents::PANDA_DEATH;
}

const SoundEvent* Panda::getEatingSound()
{
    return SoundEvents::PANDA_EAT;
}

void Panda::playStepSound(const BlockPos&, Block*)
{
    playSound(SoundEvents::PANDA_STEP, 0.15f, 1.0f);
}

ResourceLocation* Panda::getDefaultLootTable()
{
    return &BuiltInLootTables::PANDA;
}

unsigned int Panda::GetInteractTooltip(const EntityTooltipDataHolder& tooltipData)
{
    if (!tooltipData.m_pItemInstance->isEmpty())
    {
        Item* item = tooltipData.m_pItemInstance->getItem();
        if (item == Items::bamboo && !isBaby() && getInLoveValue() <= 0 && !isBreedCoolingDown()
            && hasBambooNearby())
            return IDS_TOOLTIPS_LOVEMODE;

        if ((item == Items::cake || item == Items::bamboo) && getItemSlot(EquipmentSlot::MAINHAND)->isEmpty())
            return IDS_TOOLTIPS_FEED;
    }
    return Animal::GetInteractTooltip(tooltipData);
}

uint64_t Panda::GetType()
{
    return EntityType::PANDA;
}

Panda::PandaPanicGoal::PandaPanicGoal(Panda* panda, double speedModifier) : PanicGoal(panda, speedModifier), mPanda(panda)
{
}

bool Panda::PandaPanicGoal::canUse()
{
    if (mPanda->getVariant() == VARIANT_AGGRESSIVE && !mPanda->isOnFire())
        return false;
    return PanicGoal::canUse();
}

Panda::PandaMeleeAttackGoal::PandaMeleeAttackGoal(Panda* panda, double speedModifier,
                                                  bool followingTargetEvenIfNotSeen)
    : MeleeAttackGoal(panda, speedModifier, followingTargetEvenIfNotSeen), mPanda(panda)
{
}

bool Panda::PandaMeleeAttackGoal::canUse()
{
    boost::shared_ptr<LivingEntity> target = mPanda->getTarget();
    if (mPanda->mLevel->getDifficulty() == Difficulty::PEACEFUL && target != NULL
        && Entity::instanceof(target, EntityType::PLAYER))
        return false;
    return MeleeAttackGoal::canUse();
}

void Panda::PandaMeleeAttackGoal::checkAndPerformAttack(boost::shared_ptr<LivingEntity> target, double distance)
{
    if (distance > getAttackReachSqr(target) || mTicksUntilNextAttack > 0)
        return;

    mTicksUntilNextAttack = mAttackInterval;
    mPanda->playSound(SoundEvents::PANDA_BITE, 1.0f, 1.0f);
    mPanda->doHurtTarget(target);
    if (mPanda->getVariant() != VARIANT_AGGRESSIVE)
        mPanda->triggerGroup(L"minecraft:on_calm");
}

double Panda::PandaMeleeAttackGoal::getAttackReachSqr(boost::shared_ptr<LivingEntity> target)
{
    return static_cast<double>(target->mBbWidth + 4.0f);
}

Panda::PandaHurtByOtherGoal::PandaHurtByOtherGoal(Panda* panda)
    : HurtByTargetGoal(panda, true, arrayWithLength<unsigned long long>())
{
}

void Panda::PandaHurtByOtherGoal::alertOther(boost::shared_ptr<PathfinderMob> mob,
                                             boost::shared_ptr<LivingEntity> target)
{
    boost::shared_ptr<Panda> panda = boost::dynamic_pointer_cast<Panda>(mob);
    if (panda != NULL && panda->getVariant() == VARIANT_AGGRESSIVE)
        HurtByTargetGoal::alertOther(mob, target);
}
