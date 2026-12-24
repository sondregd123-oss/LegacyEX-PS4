#include "game/core/WanderingTrader.hpp"

#include <typeinfo>
#include <vector>

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/ExperienceOrb.hpp"
#include "game/core/L10N.hpp"
#include "game/core/Llama.hpp"
#include "game/entity/mob/MobEffects.hpp"
#include "game/core/Mth.hpp"
#include "game/item/Potions.hpp"
#include "game/core/StringIds.hpp"
#include "game/core/System.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/entity/ai/AvoidEntityGoal.hpp"
#include "game/entity/ai/DrinkPotionGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/MoveTowardsRestrictionGoal.hpp"
#include "game/entity/ai/OpenDoorGoal.hpp"
#include "game/entity/ai/PanicGoal.hpp"
#include "game/entity/ai/RandomLookAroundGoal.hpp"
#include "game/entity/ai/RestrictOpenDoorGoal.hpp"
#include "game/entity/ai/TradeInterestGoal.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/entity/mob/EntityDataSerializers.hpp"
#include "game/ui/EntityTooltipDataHolder.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/entity/projectile/Arrow.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/MerchantRecipe.hpp"
#include "game/item/MerchantRecipeList.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirtBlock.hpp"
#include "game/world/block/DoublePlantBlock.hpp"
#include "game/world/block/Predicate.hpp"
#include "game/world/block/SandBlock.hpp"
#include "game/world/block/TallGrassBlock.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/world/generation/LookAtTradingPlayerGoal.hpp"
#include "game/world/generation/Player.hpp"
#include "game/core/GenericStats.hpp"

const EntityDataAccessor<bool>* WanderingTrader::DATA_TRADING = NULL;
const EntityDataAccessor<bool>* WanderingTrader::DATA_INTERESTED = NULL;
const EntityDataAccessor<bool>* WanderingTrader::DATA_USING_ITEM = NULL;

static const std::wstring DESPAWN_TIME_LEFT_KEY(L"despawnTimeLeft");
static const std::wstring INVISIBLE_KEY(L"Invisible");
static const std::wstring OFFERS_KEY(L"Offers");

static const unsigned char TRADE_REWARD_EVENT = 44;

class WanderingTraderAvoidPredicate : public Predicate<boost::shared_ptr<Entity> >
{
public:
    virtual bool apply(boost::shared_ptr<Entity> entity) const
    {
        unsigned long long type = entity->GetType();
        if ((type & EntityType::ZOMBIE) == EntityType::ZOMBIE)
            return true;
        if (type == EntityType::PIG_ZOMBIE || type == EntityType::ZOMBIE_VILLAGER)
            return true;
        if ((type & EntityType::ABSTRACT_ILLAGER) == EntityType::ABSTRACT_ILLAGER)
            return true;
        return type == EntityType::PILLAGER || type == EntityType::VEX || type == EntityType::RAVAGER;
    }
};

WanderingTrader::WanderingTrader(Level* level)
    : PathfinderMob(level),
      mAnimation(0.0f),
      mAvoidGoal(NULL),
      mOffers(NULL),
      mRecentlyHurtTicks(0),
      mDespawnTime(0),
      mDespawnFlag(false),
      mTradedEffect(false),
      mLlamaSpawnCountdown(0)
{
    fjDerivedCtorCalls();
    setSize(0.6f, 1.8f);
    float roll = mRandom->nextFloat();
    mDespawnTime = static_cast<long long>(System::processTimeInSeconds()) + (roll < 0.5f ? 3600 : 2400);
}

WanderingTrader::~WanderingTrader()
{
    delete mOffers;
}

Entity* WanderingTrader::create(Level* level)
{
    return new WanderingTrader(level);
}

void WanderingTrader::staticCtor()
{
    DATA_TRADING = SynchedEntityData::defineId<bool>(EntityType::WANDERING_TRADER, EntityType::PATHFINDER_MOB,
                                                     EntityDataSerializers::BOOLEAN);
    DATA_INTERESTED = SynchedEntityData::defineId<bool>(EntityType::WANDERING_TRADER, EntityType::PATHFINDER_MOB,
                                                  EntityDataSerializers::BOOLEAN);
    DATA_USING_ITEM = SynchedEntityData::defineId<bool>(EntityType::WANDERING_TRADER, EntityType::PATHFINDER_MOB,
                                                        EntityDataSerializers::BOOLEAN);
}

void WanderingTrader::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::WANDERING_TRADER);
}

uint64_t WanderingTrader::GetType()
{
    return EntityType::WANDERING_TRADER;
}

void WanderingTrader::defineSynchedData()
{
    PathfinderMob::defineSynchedData();
    mEntityData->createDateItem(DATA_TRADING, false);
    mEntityData->createDateItem(DATA_INTERESTED, false);
    mEntityData->createDateItem(DATA_USING_ITEM, false);
}

bool WanderingTrader::isDrinkingCondition(bool night)
{
    if (hasEffect(MobEffects::INVISIBILITY))
        return false;
    if (mLevel != NULL)
    {
        long long time = mLevel->getDayTime() % 24000 - 12000;
        bool inWindow = static_cast<unsigned long long>(time) < 6000;
        if (inWindow != night)
            return false;
    }
    if (mGoalSelector.isUsingGoal(mAvoidGoal))
        return true;
    return mRecentlyHurtTicks > 0;
}

bool WanderingTrader::drinkInvisibilityByDay(Mob* mob)
{
    if (mob->GetType() != EntityType::WANDERING_TRADER)
        return false;
    return static_cast<WanderingTrader*>(mob)->isDrinkingCondition(false);
}

bool WanderingTrader::drinkInvisibilityByNight(Mob* mob)
{
    if (mob->GetType() != EntityType::WANDERING_TRADER)
        return false;
    return static_cast<WanderingTrader*>(mob)->isDrinkingCondition(true);
}

void WanderingTrader::registerGoals()
{
    Mob::registerGoals();
    mGoalSelector.addGoal(0, new FloatGoal(this), true);
    mGoalSelector.addGoal(1, new PanicGoal(this, 0.6), true);

    std::vector<DrinkPotionGoal::PotionEntry> potions;
    potions.push_back(DrinkPotionGoal::PotionEntry(Potions::INVISIBILITY, 1.0f, &drinkInvisibilityByDay));
    potions.push_back(DrinkPotionGoal::PotionEntry(Potions::LONG_INVISIBILITY, 1.0f, &drinkInvisibilityByNight));
    mGoalSelector.addGoal(1, new DrinkPotionGoal(this, -0.2f, potions), true);

    mAvoidGoal = new AvoidEntityGoal(this, typeid(LivingEntity), new WanderingTraderAvoidPredicate(), 6.0f, 0.6,
                                     0.6);
    mGoalSelector.addGoal(2, mAvoidGoal, true);
    mGoalSelector.addGoal(3, new TradeInterestGoal(this, 6.0f, 45.0f, 1.0f, 2.0f, 2.0f), true);
    mGoalSelector.addGoal(4, new LookAtTradingPlayerGoal(this), true);
    mGoalSelector.addGoal(5, new RestrictOpenDoorGoal(this), true);
    mGoalSelector.addGoal(6, new OpenDoorGoal(this, true), true);
    mGoalSelector.addGoal(7, new MoveTowardsRestrictionGoal(this, 0.6), true);
    mGoalSelector.addGoal(8, new LookAtPlayerGoal(this, typeid(Player), 8.0f, 0.02f, 360, 360), true);
    mGoalSelector.addGoal(9, new RandomLookAroundGoal(this), true);
}

void WanderingTrader::registerAttributes()
{
    PathfinderMob::registerAttributes();
    getAttribute(SharedMonsterAttributes::MAX_HEALTH)->setBaseValue(20.0);
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.5);
}

void WanderingTrader::tick()
{
    PathfinderMob::tick();
    if (!mLevel->mIsClientSide)
    {
        if (--mLlamaSpawnCountdown == 0)
            spawnLlamas();
    }
    if (mRecentlyHurtTicks > 0)
        --mRecentlyHurtTicks;
    if (mLevel->mIsClientSide && mTradedEffect)
        mTradedEffect = false;
}

void WanderingTrader::spawnLlamas()
{
    for (int i = 0; i < 2; ++i)
    {
        boost::shared_ptr<Llama> llama(new Llama(mLevel));
        llama->moveTo(mX, mY, mZ, mYRot, 0.0f);
        llama->finalizeMobSpawn(mLevel->getCurrentDifficultyAt(BlockPos(llama)), NULL, L"");
        if (!mLevel->addEntity(llama))
            continue;
        llama->setTraderLlama();
        llama->setLeashedTo(shared_from_this(), true);
    }
}

void WanderingTrader::removeLlamas()
{
    AABB* box = AABB::newTemp(mX - 7.0, mY - 7.0, mZ - 7.0, mX + 7.0, mY + 7.0, mZ + 7.0);
    std::vector<boost::shared_ptr<Entity> >* llamas = mLevel->getEntitiesOfClass(typeid(Llama), box);
    if (llamas == NULL)
        return;
    for (std::vector<boost::shared_ptr<Entity> >::iterator it = llamas->begin(); it != llamas->end(); ++it)
    {
        boost::shared_ptr<Llama> llama = boost::static_pointer_cast<Llama>(*it);
        if (llama->isLeashed() && llama->getLeashHolder().get() == this)
            llama->remove();
    }
    delete llamas;
}

bool WanderingTrader::hurt(const DamageSource* source, float damage)
{
    if (source != NULL && dynamic_cast<const EntityDamageSource*>(source) != NULL)
    {
        boost::shared_ptr<Entity> attacker = source->getEntity();
        if (attacker != NULL && eTYPE_DERIVED_FROM(EntityType::PLAYER, attacker->GetType())
            && !boost::static_pointer_cast<Player>(attacker)->isAllowedToAttackAnimals())
            return false;
        if (attacker != NULL && eTYPE_DERIVED_FROM(EntityType::ARROW, attacker->GetType()))
        {
            boost::shared_ptr<Entity> owner = boost::static_pointer_cast<Arrow>(attacker)->mOwner;
            if (owner != NULL && eTYPE_DERIVED_FROM(EntityType::PLAYER, owner->GetType())
                && !boost::static_pointer_cast<Player>(owner)->isAllowedToAttackAnimals())
                return false;
        }
    }

    boost::shared_ptr<Entity> direct = source->getDirectEntity();
    if (direct != NULL && eTYPE_DERIVED_FROM(EntityType::PLAYER, direct->GetType())
        && !boost::static_pointer_cast<Player>(direct)->isAllowedToAttackAnimals())
        return false;

    boost::shared_ptr<Entity> attacker = source->getEntity();
    if (attacker != NULL && !eTYPE_DERIVED_FROM(EntityType::PLAYER, attacker->GetType()))
        mRecentlyHurtTicks = 100;
    return PathfinderMob::hurt(source, damage);
}

void WanderingTrader::addAdditonalSaveData(CompoundTag* tag)
{
    tag->putLong(DESPAWN_TIME_LEFT_KEY, mDespawnTime - static_cast<long long>(System::processTimeInSeconds()));
    PathfinderMob::addAdditonalSaveData(tag);
    tag->putBoolean(INVISIBLE_KEY, isInvisible());
    if (mOffers != NULL)
        tag->put(OFFERS_KEY, mOffers->createTag());
}

void WanderingTrader::readAdditionalSaveData(CompoundTag* tag)
{
    mDespawnTime = static_cast<long long>(System::processTimeInSeconds()) + tag->getLong(DESPAWN_TIME_LEFT_KEY);
    PathfinderMob::readAdditionalSaveData(tag);
    setInvisible(tag->getBoolean(INVISIBLE_KEY));
    if (tag->contains(OFFERS_KEY))
    {
        delete mOffers;
        mOffers = new MerchantRecipeList(tag->getCompound(OFFERS_KEY));
    }
}

unsigned int WanderingTrader::GetInteractTooltip(const EntityTooltipDataHolder& holder)
{
    if (holder.m_pItemInstance->getItem() == Items::nameTag && holder.m_pItemInstance->hasCustomHoverName())
    {
        if (!hasCustomName())
            return IDS_TOOLTIPS_NAME;
        if (holder.m_pItemInstance->getHoverName().compare(getCustomName()) == 0)
            return IDS_NONE;
        return IDS_TOOLTIPS_NAME;
    }
    return IDS_TOOLTIPS_TRADE;
}

void WanderingTrader::handleEntityEvent(unsigned char event, int data)
{
    if (event == TRADE_REWARD_EVENT)
    {
        mTradedEffect = true;
        return;
    }
    PathfinderMob::handleEntityEvent(event, data);
}

bool WanderingTrader::isDespawnProtected()
{
    return true;
}

bool WanderingTrader::canBeLeashed(const boost::shared_ptr<Player>&)
{
    return false;
}

bool WanderingTrader::removeWhenFarAway()
{
    if (mLevel->mIsClientSide)
        return false;
    if (mDespawnFlag)
        return true;
    if (static_cast<long long>(System::processTimeInSeconds()) > mDespawnTime)
        return true;
    MerchantRecipeList* offers = getOffers(boost::shared_ptr<Player>());
    for (MerchantRecipeList::iterator it = offers->begin(); it != offers->end(); ++it)
    {
        if ((*it)->getUses() < (*it)->getMaxUses())
            return false;
    }
    return true;
}

void WanderingTrader::checkDespawn()
{
    if (isPersistenceRequired())
    {
        mNoActionTime = 0;
        return;
    }

    boost::shared_ptr<Entity> player = mLevel->getNearestPlayer(shared_from_this(), -1.0, -1.0);
    if (player == NULL)
        return;

    double dx = player->mX - mX;
    double dy = player->mY - mY;
    double dz = player->mZ - mZ;
    double distSq = dx * dx + dy * dy + dz * dz;

    if (removeWhenFarAway() && distSq > 16384.0)
    {
        removeLlamas();
        remove();
    }

    if (mNoActionTime > 600 && mRandom->nextInt(800) == 0 && distSq > 1024.0 && removeWhenFarAway())
    {
        removeLlamas();
        remove();
    }
    else if (distSq < 1024.0)
    {
        mNoActionTime = 0;
    }
}

MobGroupData* WanderingTrader::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                               const std::wstring& reason)
{
    mLlamaSpawnCountdown = 2;
    return PathfinderMob::finalizeMobSpawn(difficulty, data, reason);
}

bool WanderingTrader::mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
{
    not_null_ptr<ItemInstance> item = player->getItemInHand(hand);
    if (item->getItem() == Items::nameTag)
    {
        item->interactEnemy(player, boost::static_pointer_cast<LivingEntity>(shared_from_this()), hand);
        return true;
    }

    if (!isAlive() || getTradingPlayer() != NULL)
        return PathfinderMob::mobInteract(player, hand);

    if (!mLevel->mIsClientSide)
    {
        if (getOffers(player)->empty())
            return PathfinderMob::mobInteract(player, hand);

        setTradingPlayer(player);
        getOffers(player)->setSpecialPrice(player->hasEffect(MobEffects::HERO_OF_THE_VILLAGE) ? -4 : 0);
        boost::shared_ptr<Merchant> merchant = boost::dynamic_pointer_cast<Merchant>(shared_from_this());
        player->openTrading(merchant, hasCustomName() ? getCustomName() : L"", getId());
    }
    return true;
}

std::wstring WanderingTrader::getDisplayName()
{
    return L10N::GetString(IDS_WANDERING_TRADER);
}

const SoundEvent* WanderingTrader::getAmbientSound()
{
    return SoundEvents::WANDERING_TRADER_AMBIENT;
}

const SoundEvent* WanderingTrader::getHurtSound(const DamageSource*)
{
    return SoundEvents::WANDERING_TRADER_HURT;
}

const SoundEvent* WanderingTrader::getDeathSound()
{
    return SoundEvents::WANDERING_TRADER_DEATH;
}

const SoundEvent* WanderingTrader::getDrinkingSound(const not_null_ptr<ItemInstance>& item)
{
    if (item->getItem() == Items::milkBucket)
        return SoundEvents::WANDERING_TRADER_DRINK_MILK;
    return SoundEvents::WANDERING_TRADER_DRINK_POTION;
}

void WanderingTrader::updateModelAnimation()
{
    PathfinderMob::updateModelAnimation();
    if (mEntityData->get(DATA_INTERESTED))
    {
        if (mAnimation < 1.0f)
            mAnimation = Mth::clamp(mAnimation + 0.5f, 0.0f, 1.0f);
    }
    else if (mAnimation > 0.0f)
    {
        mAnimation = Mth::clamp(mAnimation - 0.5f, 0.0f, 1.0f);
    }
}

bool WanderingTrader::isUsingItemFlag()
{
    return mEntityData->get(DATA_USING_ITEM);
}

void WanderingTrader::setUsingItemFlag(bool usingItem)
{
    mEntityData->set(DATA_USING_ITEM, usingItem, true);
}

void WanderingTrader::setTradingPlayer(const boost::shared_ptr<Player>& player)
{
    mEntityData->set(DATA_TRADING, player != NULL, true);
    mTradingPlayer = player;
}

boost::shared_ptr<Player> WanderingTrader::getTradingPlayer()
{
    return mTradingPlayer.lock();
}

bool WanderingTrader::isTrading()
{
    return mEntityData->get(DATA_TRADING);
}

MerchantRecipeList* WanderingTrader::getOffers(const boost::shared_ptr<Player>&)
{
    if (mOffers == NULL)
    {
        mOffers = new MerchantRecipeList();
        addOffers(mOffers, getRandom());
    }
    return mOffers;
}

void WanderingTrader::overrideOffers(MerchantRecipeList*)
{
}

void WanderingTrader::notifyTrade(MerchantRecipe* recipe)
{
    recipe->increaseUses();
    mAmbientSoundTime = -getAmbientSoundInterval();
    playSound(getTradingPlayer() == NULL ? SoundEvents::VILLAGER_TRADING : SoundEvents::VILLAGER_YES,
              getSoundVolume(), getVoicePitch());
    int experience = mRandom->nextInt(4) + 3;

#ifdef MINECRAFT_PC
    boost::shared_ptr<Player> trader = getTradingPlayer();
    if (recipe->isDiscounted() && trader != NULL)
        trader->awardStat(GenericStats::buyLowSellHigh(), GenericStats::param_noArgs());
#endif

    if (recipe->shouldRewardExp())
    {
        boost::shared_ptr<ExperienceOrb> orb(new ExperienceOrb(mLevel, mX, mY + 0.5, mZ, experience));
        mLevel->addEntity(orb);
        mLevel->broadcastEntityEvent(shared_from_this(), TRADE_REWARD_EVENT, 0);
    }
}

void WanderingTrader::notifyTradeUpdated(const not_null_ptr<ItemInstance>& item)
{
    if (!mLevel->mIsClientSide && mAmbientSoundTime > 20 - getAmbientSoundInterval())
    {
        mAmbientSoundTime = -getAmbientSoundInterval();
        playSound(item->isEmpty() ? SoundEvents::VILLAGER_NO : SoundEvents::VILLAGER_YES, getSoundVolume(),
                  getVoicePitch());
    }
}

bool WanderingTrader::isAvailableToTrade()
{
    return !mRemoved;
}

Level* WanderingTrader::getLevel()
{
    return mLevel;
}

BlockPos WanderingTrader::getPosition()
{
    return BlockPos(shared_from_this());
}

void WanderingTrader::setInterested(bool interested)
{
    mEntityData->set(DATA_INTERESTED, interested, true);
}

void WanderingTrader::getRopeHoldPosition(float partialTick, double& x, double& y, double& z)
{
    float half = partialTick * 0.5f;
    double yaw = (mYBodyRotO + (mYBodyRot - mYBodyRotO) * half) * Mth::DEG_TO_RAD;
    double pitch = (mXRotO + (mXRot - mXRotO) * half) * Mth::DEG_TO_RAD;
    double eye = getEyeHeight() * 0.7;
    x = mXo + (mX - mXo) * partialTick - std::sin(yaw) * 0.4;
    y = (mYo + eye) + ((mY + eye) - (mYo + eye)) * partialTick + std::sin(pitch) * -0.5 - 0.25;
    z = mZo + (mZ - mZo) * partialTick + std::cos(yaw) * 0.4;
}

void WanderingTrader::setDespawnFlag()
{
    mDespawnFlag = true;
}

static void addOffer(std::vector<MerchantRecipe*>& offers, int emeralds, const not_null_ptr<ItemInstance>& sell,
                     int maxUses)
{
    not_null_ptr<ItemInstance> buy(new ItemInstance(Items::emerald, emeralds));
    offers.push_back(new MerchantRecipe(buy, ItemInstance::EMPTY, sell, 0, maxUses));
}

void WanderingTrader::addOffers(MerchantRecipeList* list, Random* random)
{
    std::vector<MerchantRecipe*> offers;
    addOffer(offers, 2, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::sea_pickle, 1)), 16);
    addOffer(offers, 4, not_null_ptr<ItemInstance>(new ItemInstance(Items::slimeBall, 1)), 9);
    addOffer(offers, 2, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::glowstone, 1)), 8);
    addOffer(offers, 5, not_null_ptr<ItemInstance>(new ItemInstance(Items::nautilus, 1)), 8);
    addOffer(offers, 5,
             not_null_ptr<ItemInstance>(
                 new ItemInstance(Blocks::tallgrass, 1, TallGrassBlock::Variant::FERN->getData())),
             16);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Items::reeds, 1)), 16);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::pumpkin, 1)), 8);
    addOffer(offers, 3, not_null_ptr<ItemInstance>(new ItemInstance(Items::kelp, 1)), 16);
    addOffer(offers, 3, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::cactus, 1)), 8);

    std::vector<not_null_ptr<ItemInstance> > flowers;
    flowers.push_back(not_null_ptr<ItemInstance>(new ItemInstance(Blocks::yellow_flower, 1)));
    flowers.push_back(not_null_ptr<ItemInstance>(new ItemInstance(Blocks::red_flower, 1, random->nextInt(11))));
    flowers.push_back(not_null_ptr<ItemInstance>(
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::SUNFLOWER->getData())));
    flowers.push_back(not_null_ptr<ItemInstance>(
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::SYRINGA->getData())));
    flowers.push_back(not_null_ptr<ItemInstance>(
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::ROSE->getData())));
    flowers.push_back(not_null_ptr<ItemInstance>(
        new ItemInstance(Blocks::double_plant, 1, DoublePlantBlock::Variant::PAEONIA->getData())));
    addOffer(offers, 1, flowers[random->nextInt(static_cast<int>(flowers.size()))], 16);

    Item* seeds[] = {Items::wheatSeeds, Items::pumpkinSeeds, Items::melonSeeds, Items::beetrootSeeds};
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(seeds[random->nextInt(4)], 1)), 16);

    addOffer(offers, 5, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::sapling, 1, random->nextInt(6))), 16);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Items::dye, 3, random->nextInt(16))), 16);
    addOffer(offers, 3, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::coral_block, 1, random->nextInt(5))), 6);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::vine, 1)), 8);
    Block* mushroom = random->nextBoolean() ? Blocks::red_mushroom : Blocks::brown_mushroom;
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(mushroom, 1)), 16);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::sand, 8)), 16);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::waterlily, 2)), 16);
    addOffer(offers, 1,
             not_null_ptr<ItemInstance>(new ItemInstance(Blocks::sand, 4, SandBlock::Variant::RED_SAND->getData())),
             16);
    addOffer(offers, 1, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::red_sandstone, 4)), 16);

    for (int i = 0; i < 5; ++i)
    {
        int index = random->nextInt(static_cast<int>(offers.size()));
        list->push_back(offers[index]);
        offers.erase(offers.begin() + index);
    }
    for (std::vector<MerchantRecipe*>::iterator it = offers.begin(); it != offers.end(); ++it)
        delete *it;

    std::vector<MerchantRecipe*> rare;
    switch (random->nextInt(6))
    {
    case 1:
        addOffer(rare, 5, not_null_ptr<ItemInstance>(new ItemInstance(Items::tropicalBucket, 1)), 4);
        break;
    case 2:
        addOffer(rare, 3, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::packed_ice, 1)), 32);
        break;
    case 3:
        addOffer(rare, 6, not_null_ptr<ItemInstance>(new ItemInstance(Blocks::blue_ice, 1)), 16);
        break;
    case 4:
        addOffer(rare, 1, not_null_ptr<ItemInstance>(new ItemInstance(Items::gunpowder, 1)), 16);
        break;
    case 5:
        addOffer(rare, 3,
                 not_null_ptr<ItemInstance>(
                     new ItemInstance(Blocks::dirt, 1, DirtBlock::Variant::PODZOL->getData())),
                 22);
        break;
    default:
        addOffer(rare, 5, not_null_ptr<ItemInstance>(new ItemInstance(Items::pufferBucket, 1)), 4);
        break;
    }
    list->push_back(rare[0]);
}
