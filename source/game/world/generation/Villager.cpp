#include "game/world/generation/Villager.hpp"
#include "game/entity/mob/EntityEvent.hpp"
#include "game/core/StringIds.hpp"
#include "game/core/EntityType.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/render/ParticleType.hpp"
#include "game/core/AttributeInstance.hpp"
#include "game/core/BuiltInLootTables.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/DifficultyInstance.hpp"
#include "game/core/DyeColor.hpp"
#include "game/core/EvocationIllager.hpp"
#include "game/core/ExperienceOrb.hpp"
#include "game/core/L10N.hpp"
#include "game/core/Mth.hpp"
#include "game/core/PathFinder.hpp"
#include "game/core/UniqueTypeWalker.hpp"
#include "game/core/Vex.hpp"
#include "game/core/VindicationIllager.hpp"
#include "game/core/Witch.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/DataFixerUpper.hpp"
#include "game/data/ListTag.hpp"
#include "game/entity/ai/AvoidEntityGoal.hpp"
#include "game/entity/ai/ExploreOutskirtsGoal.hpp"
#include "game/entity/ai/FloatGoal.hpp"
#include "game/entity/ai/GoalSelector.hpp"
#include "game/entity/ai/GroundPathNavigation.hpp"
#include "game/entity/ai/HideGoal.hpp"
#include "game/entity/ai/InspectBookshelfGoal.hpp"
#include "game/entity/ai/InteractGoal.hpp"
#include "game/entity/ai/MakeLoveGoal.hpp"
#include "game/entity/ai/MingleGoal.hpp"
#include "game/entity/ai/MoveIndoorsGoal.hpp"
#include "game/entity/ai/MoveTowardsRestrictionGoal.hpp"
#include "game/entity/ai/OpenDoorGoal.hpp"
#include "game/entity/ai/PanicGoal.hpp"
#include "game/entity/ai/PickupItemsGoal.hpp"
#include "game/entity/ai/PlayGoal.hpp"
#include "game/entity/ai/RandomStrollGoal.hpp"
#include "game/entity/ai/ReceiveLoveGoal.hpp"
#include "game/entity/ai/RestrictOpenDoorGoal.hpp"
#include "game/entity/ai/SleepGoal.hpp"
#include "game/entity/ai/TakeFlowerGoal.hpp"
#include "game/entity/ai/WaterAvoidingRandomStrollGoal.hpp"
#include "game/entity/ai/WorkGoal.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/entity/mob/EntityDataSerializers.hpp"
#include "game/entity/mob/EntityIO.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/entity/mob/MobEffectInstance.hpp"
#include "game/entity/mob/MobEffects.hpp"
#include "game/entity/mob/SharedMonsterAttributes.hpp"
#include "game/entity/mob/SynchedEntityData.hpp"
#include "game/entity/mob/Zombie.hpp"
#include "game/entity/projectile/Arrow.hpp"
#include "game/item/EnchantedBookItem.hpp"
#include "game/item/Enchantment.hpp"
#include "game/item/EnchantmentHelper.hpp"
#include "game/item/EnchantmentInstance.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/ItemListDataWalker.hpp"
#include "game/item/Items.hpp"
#include "game/item/MapItem.hpp"
#include "game/item/MapItemSavedData.hpp"
#include "game/item/MerchantRecipe.hpp"
#include "game/item/MerchantRecipeList.hpp"
#include "game/item/SimpleContainer.hpp"
#include "game/item/SpawnEggItem.hpp"
#include "game/ui/EntityTooltipDataHolder.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/HarvestFarmBlockGoal.hpp"
#include "game/world/block/MappedRegistry.hpp"
#include "game/world/generation/LargeFeature.hpp"
#include "game/world/generation/LookAtPlayerGoal.hpp"
#include "game/world/generation/LookAtTradingPlayerGoal.hpp"
#include "game/world/generation/Player.hpp"
#include "game/world/generation/PlayerUID.hpp"
#include "game/world/generation/TradeWithPlayerGoal.hpp"
#include "game/world/generation/Village.hpp"
#include "game/world/generation/VillagerInteractGoal.hpp"
#include "game/world/generation/Villages.hpp"
#include "game/item/ItemId.hpp"
#include "game/entity/ai/TradeInterestGoal.hpp"
#include "game/world/biome/DesertBiome.hpp"
#include "game/world/biome/IceBiome.hpp"
#include "game/core/GenericStats.hpp"
#include "game/world/biome/JungleBiome.hpp"
#include "game/world/biome/SavannaBiome.hpp"
#include "game/world/biome/SwampBiome.hpp"
#include "game/world/biome/TaigaBiome.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/world/generation/DwellerComponent.hpp"
#include "game/world/generation/RaidComponent.hpp"
#include "game/world/generation/ScheduleComponent.hpp"
#include "game/world/generation/VillageManager.hpp"
#include "game/world/generation/VillagerTrades.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

const EntityDataAccessor<int>* Villager::DATA_PROFESSION = NULL;
const EntityDataAccessor<int>* Villager::DATA_CAREER = NULL;
const EntityDataAccessor<int>* Villager::DATA_TRADING = NULL;
const EntityDataAccessor<int>* Villager::DATA_SKIN_ID = NULL;
const EntityDataAccessor<int>* Villager::DATA_BIOME_ID = NULL;
const EntityDataAccessor<int>* Villager::DATA_R11_PROFESSION = NULL;
const EntityDataAccessor<int>* Villager::DATA_TRADE_TIER = NULL;
const EntityDataAccessor<int>* Villager::DATA_TRADE_XP = NULL;
const EntityDataAccessor<bool>* Villager::DATA_INTERESTED = NULL;
const EntityDataAccessor<bool>* Villager::DATA_SLEEPING = NULL;
std::vector<std::vector<std::vector<arrayWithLength<Villager::ItemListing*> > > > Villager::sTrades;

Villager::PriceRange::PriceRange()
{
    mMin = 0;
    mMax = 0;
}

Villager::PriceRange::PriceRange(int min, int max)
{
    mMin = min;
    mMax = max;
}

int Villager::PriceRange::getValue(Random* random)
{
    if (mMin >= mMax)
    {
        return mMin;
    }

    return mMin + random->nextInt(mMax - mMin + 1);
}

Villager::EmeraldForItems::EmeraldForItems(Item* item, PriceRange price)
{
    mItem = item;
    mPrice = price;
}

void Villager::EmeraldForItems::addMerchantRecipe(boost::shared_ptr<Merchant>, MerchantRecipeList* recipes,
                                                  Random* random)
{
    recipes->push_back(new MerchantRecipe(
        not_null_ptr<ItemInstance>(new ItemInstance(mItem, mPrice.getValue(random), 0)), Items::emerald));
}

Villager::ItemForEmeralds::ItemForEmeralds(Item* item, const PriceRange& price) : mItem(item)
{
    mPrice = price;
}

Villager::ItemForEmeralds::ItemForEmeralds(const ItemInstance& item, const PriceRange& price) : mItem(item)
{
    mPrice = price;
}

void Villager::ItemForEmeralds::addMerchantRecipe(boost::shared_ptr<Merchant>, MerchantRecipeList* recipes,
                                                  Random* random)
{
    int value = mPrice.getValue(random);
    not_null_ptr<ItemInstance> buy = ItemInstance::EMPTY;
    not_null_ptr<ItemInstance> sell = ItemInstance::EMPTY;

    if (value < 0)
    {
        buy = new ItemInstance(Items::emerald, 1, 0);
        sell = new ItemInstance(mItem.getItem(), -value, mItem.getAuxValue());
    }
    else
    {
        buy = new ItemInstance(Items::emerald, value, 0);
        sell = new ItemInstance(mItem.getItem(), 1, mItem.getAuxValue());
    }

    recipes->push_back(new MerchantRecipe(buy, sell));
}

Villager::EnchantedItemForEmeralds::EnchantedItemForEmeralds(Item* item, const PriceRange& price) : mItem(item)
{
    mPrice = price;
}

void Villager::EnchantedItemForEmeralds::addMerchantRecipe(boost::shared_ptr<Merchant>, MerchantRecipeList* recipes,
                                                           Random* random)
{
    not_null_ptr<ItemInstance> buy(new ItemInstance(Items::emerald, mPrice.getValue(random), 0));
    not_null_ptr<ItemInstance> sell(new ItemInstance(mItem.getItem(), 1, mItem.getAuxValue()));
    sell = EnchantmentHelper::enchantItem(random, sell, random->nextInt(15) + 5, false);
    recipes->push_back(new MerchantRecipe(buy, sell));
}

Villager::ItemAndEmeraldToItem::ItemAndEmeraldToItem(Item* firstItem, const PriceRange& firstPrice, Item* secondItem,
                                                     const PriceRange& secondPrice)
    : mFirstItem(firstItem),
      mSecondItem(secondItem)
{
    mFirstPrice = firstPrice;
    mSecondPrice = secondPrice;
}

void Villager::ItemAndEmeraldToItem::addMerchantRecipe(boost::shared_ptr<Merchant>, MerchantRecipeList* recipes,
                                                       Random* random)
{
    int firstCount = mFirstPrice.getValue(random);
    int secondCount = mSecondPrice.getValue(random);
    recipes->push_back(new MerchantRecipe(
        not_null_ptr<ItemInstance>(new ItemInstance(mFirstItem.getItem(), firstCount, mFirstItem.getAuxValue())),
        not_null_ptr<ItemInstance>(new ItemInstance(Items::emerald)),
        not_null_ptr<ItemInstance>(new ItemInstance(mSecondItem.getItem(), secondCount, mSecondItem.getAuxValue())), 0,
        7));
}

Villager::EnchantBookForEmeralds::EnchantBookForEmeralds()
{
}

void Villager::EnchantBookForEmeralds::addMerchantRecipe(boost::shared_ptr<Merchant>, MerchantRecipeList* recipes,
                                                         Random* random)
{
    Enchantment* enchantment = Enchantment::enchantmentRegistry->getRandom(random);
    int level = Mth::nextInt(random, enchantment->getMinLevel(), enchantment->getMaxLevel());
    not_null_ptr<ItemInstance> enchantedBook = EnchantedBookItem::createForEnchantment(
        new EnchantmentInstance(enchantment, level));
    int cost = random->nextInt(level * 10 + 5) + 2 + level * 3;

    if (enchantment->isTreasureOnly())
    {
        cost *= 2;
    }

    if (cost > 64)
    {
        cost = 64;
    }

    recipes->push_back(new MerchantRecipe(not_null_ptr<ItemInstance>(new ItemInstance(Items::book)),
                                          not_null_ptr<ItemInstance>(new ItemInstance(Items::emerald, cost)),
                                          enchantedBook, 0, 7));
}

Villager::TreasureMapForEmeralds::TreasureMapForEmeralds(const PriceRange& price, std::wstring name,
                                                         const MapDecoration::Type* icon)
{
    mPrice = price;
    mName = name;
    mIcon = icon;
}

void Villager::TreasureMapForEmeralds::addMerchantRecipe(boost::shared_ptr<Merchant> merchant,
                                                         MerchantRecipeList* recipes, Random* random)
{
    int value = mPrice.getValue(random);
    Level* level = merchant->getLevel();
    BlockPos position = merchant->getPosition();
    BlockPos* target = level->findNearestMapFeature(mName, position, false);

    if (target != NULL)
    {
        not_null_ptr<ItemInstance> map = MapItem::setupNewMap(PlayerUID(0), level, 0, (double)target->x,
                                                              (double)target->z, 3, true, true);
        MapItem::renderBiomePreviewMap(level, map);
        MapItemSavedData::addTargetDecoration(map, *target, L"+", mIcon);

        if (mName == LargeFeature::MONUMENT)
        {
            map->setTranslatableName(IDS_ITEM_FILLED_MAP_OCEAN_MONUMENT);
        }
        else
        {
            map->setTranslatableName(mName == LargeFeature::MANSION ? IDS_ITEM_FILLED_MAP_WOODLAND_MANSION
                                                                    : IDS_DESC_MAP);
        }

        recipes->push_back(new MerchantRecipe(not_null_ptr<ItemInstance>(new ItemInstance(Items::emerald, value)),
                                              not_null_ptr<ItemInstance>(new ItemInstance(Items::compass)), map, 0, 7));
    }
}

Villager::Villager(Level* level) : AgableMob(level)
{
    _init(0);
}

Villager::~Villager()
{
    if (mInventory != NULL)
    {
        delete mInventory;
    }

    delete mOffers;
    delete mDweller;
    delete mRaid;
    for (int group = 0; group < GROUP_COUNT; ++group)
    {
        for (size_t i = 0; i < mGroupGoals[group].size(); ++i)
            delete mGroupGoals[group][i].mGoal;
        delete mGroupSchedules[group];
    }
}

Entity* Villager::create(Level* level)
{
    return new Villager(level);
}

void Villager::_init(int profession)
{
    for (int group = 0; group < GROUP_COUNT; ++group)
        mGroupSchedules[group] = NULL;
    mSchedule = NULL;
    mGroups = 0;
    mShareables = NULL;
    fjDerivedCtorCalls();
    setProfession(profession);
    setSize(0.6f, useTradeTiers() ? 1.8f : 1.95f);
    mRandomTickDivider = 0;
    mInLove = false;
    mChasing = false;
    mVillage = boost::weak_ptr<Village>();
    mTradingPlayer = boost::weak_ptr<Player>();
    mOffers = NULL;
    mTimeUntilReset = 0;
    mNeedsInitialization = false;
    mWillingToBreed = false;
    mRiches = 0;
    mLastTradedPlayerName = L"";
    mRewardPlayersInVillage = false;
    mCareerLevel = 0;
    mAdditionalTasksSet = false;
    mInventory = new SimpleContainer(IDS_ITEMS, L"", false, 8);
    mDweller = useTradeTiers()
                   ? new DwellerComponent(this, VillageDwelling::ROLE_INHABITANT, 40, 60, true, true, 5, 10.0f)
                   : NULL;
    mRaid = useTradeTiers() ? new RaidComponent() : NULL;
    mLover = false;
    mInterestAnimation = 0.0f;
    static_cast<GroundPathNavigation*>(getNavigation())->setCanOpenDoors(true);
    if (useTradeTiers())
        getNavigation()->getPathFinder()->setMaxVisitedNodes(128 * 16);
    setCanPickUpLoot(true);
    mCategories |= EntityCategory::eEntityCategory_Villager;
}

void Villager::staticCtor()
{
    DATA_PROFESSION = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                  EntityDataSerializers::INT);
    DATA_CAREER = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB, EntityDataSerializers::INT);
    DATA_TRADING = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                               EntityDataSerializers::INT);
    if (PcUpdate114Enabled())
    {
        DATA_SKIN_ID = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB, EntityDataSerializers::INT);
        DATA_BIOME_ID = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                    EntityDataSerializers::INT);
        DATA_R11_PROFESSION = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                          EntityDataSerializers::INT);
        DATA_TRADE_TIER = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                      EntityDataSerializers::INT);
        DATA_TRADE_XP = SynchedEntityData::defineId(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                    EntityDataSerializers::INT);
        DATA_INTERESTED = SynchedEntityData::defineId<bool>(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                            EntityDataSerializers::BOOLEAN);
        DATA_SLEEPING = SynchedEntityData::defineId<bool>(EntityType::VILLAGER, EntityType::AGABLE_MOB,
                                                          EntityDataSerializers::BOOLEAN);
    }

    std::vector<std::vector<arrayWithLength<ItemListing*> > > profession;
    std::vector<arrayWithLength<ItemListing*> > career;

    static ItemListing* farmerTier1[] = {
        new EmeraldForItems(Items::wheat, PriceRange(18, 22)), new EmeraldForItems(Items::potato, PriceRange(15, 19)),
        new EmeraldForItems(Items::carrot, PriceRange(15, 19)), new ItemForEmeralds(Items::bread, PriceRange(-4, -2))};
    career.push_back(arrayWithLength<ItemListing*>(farmerTier1, 4));

    static ItemListing* farmerTier2[] = {new EmeraldForItems(Item::byBlock(Blocks::pumpkin), PriceRange(8, 13)),
                                         new ItemForEmeralds(Items::pumpkinPie, PriceRange(-3, -2))};
    career.push_back(arrayWithLength<ItemListing*>(farmerTier2, 2));

    static ItemListing* farmerTier3[] = {new EmeraldForItems(Item::byBlock(Blocks::melon_block), PriceRange(7, 12)),
                                         new ItemForEmeralds(Items::apple, PriceRange(-7, -5))};
    career.push_back(arrayWithLength<ItemListing*>(farmerTier3, 2));

    static ItemListing* farmerTier4[] = {new ItemForEmeralds(Items::cookie, PriceRange(-10, -6)),
                                         new ItemForEmeralds(Items::cake, PriceRange(1, 1))};
    career.push_back(arrayWithLength<ItemListing*>(farmerTier4, 2));
    profession.push_back(career);
    career.clear();

    static ItemListing* fishermanTier1[] = {
        new EmeraldForItems(Items::string, PriceRange(15, 20)), new EmeraldForItems(Items::coal, PriceRange(16, 24)),
        new ItemAndEmeraldToItem(Items::fish, PriceRange(6, 6), Items::cookedFish, PriceRange(6, 6))};
    career.push_back(arrayWithLength<ItemListing*>(fishermanTier1, 3));

    static ItemListing* fishermanTier2[] = {new EnchantedItemForEmeralds(Items::fishingRod, PriceRange(7, 8))};
    career.push_back(arrayWithLength<ItemListing*>(fishermanTier2, 1));
    profession.push_back(career);
    career.clear();

    static ItemListing* shepherdTier1[] = {new EmeraldForItems(Item::byBlock(Blocks::wool), PriceRange(16, 22)),
                                           new ItemForEmeralds(Items::shears, PriceRange(3, 4))};
    career.push_back(arrayWithLength<ItemListing*>(shepherdTier1, 2));

    static ItemListing* shepherdTier2[] = {
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 0), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 1), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 2), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 3), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 4), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 5), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 6), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 7), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 8), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 9), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 10), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 11), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 12), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 13), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 14), PriceRange(1, 2)),
        new ItemForEmeralds(ItemInstance(Item::byBlock(Blocks::wool), 1, 15), PriceRange(1, 2))};
    career.push_back(arrayWithLength<ItemListing*>(shepherdTier2, 16));
    profession.push_back(career);
    career.clear();

    static ItemListing* fletcherTier1[] = {new EmeraldForItems(Items::string, PriceRange(15, 20)),
                                           new ItemForEmeralds(Items::arrow, PriceRange(-12, -8))};
    career.push_back(arrayWithLength<ItemListing*>(fletcherTier1, 2));

    static ItemListing* fletcherTier2[] = {
        new ItemForEmeralds(Items::bow, PriceRange(2, 3)),
        new ItemAndEmeraldToItem(Item::byBlock(Blocks::gravel), PriceRange(10, 10), Items::flint, PriceRange(6, 10))};
    career.push_back(arrayWithLength<ItemListing*>(fletcherTier2, 2));
    profession.push_back(career);
    career.clear();

    sTrades.push_back(profession);
    profession.clear();

    static ItemListing* librarianTier1[] = {new EmeraldForItems(Items::paper, PriceRange(24, 36)),
                                            new EnchantBookForEmeralds()};
    career.push_back(arrayWithLength<ItemListing*>(librarianTier1, 2));

    static ItemListing* librarianTier2[] = {new EmeraldForItems(Items::book, PriceRange(8, 10)),
                                            new ItemForEmeralds(Items::compass, PriceRange(10, 12)),
                                            new ItemForEmeralds(Item::byBlock(Blocks::bookshelf), PriceRange(3, 4))};
    career.push_back(arrayWithLength<ItemListing*>(librarianTier2, 3));

    static ItemListing* librarianTier3[] = {new EmeraldForItems(Items::writtenBook, PriceRange(2, 2)),
                                            new ItemForEmeralds(Items::clock, PriceRange(10, 12)),
                                            new ItemForEmeralds(Item::byBlock(Blocks::glass), PriceRange(-5, -3))};
    career.push_back(arrayWithLength<ItemListing*>(librarianTier3, 3));

    static ItemListing* librarianTier4[] = {new EnchantBookForEmeralds()};
    career.push_back(arrayWithLength<ItemListing*>(librarianTier4, 1));

    static ItemListing* librarianTier5[] = {new EnchantBookForEmeralds()};
    career.push_back(arrayWithLength<ItemListing*>(librarianTier5, 1));

    static ItemListing* librarianTier6[] = {new ItemForEmeralds(Items::nameTag, PriceRange(20, 22))};
    career.push_back(arrayWithLength<ItemListing*>(librarianTier6, 1));
    profession.push_back(career);
    career.clear();

    static ItemListing* cartographerTier1[] = {new EmeraldForItems(Items::paper, PriceRange(24, 36))};
    career.push_back(arrayWithLength<ItemListing*>(cartographerTier1, 1));

    static ItemListing* cartographerTier2[] = {new EmeraldForItems(Items::compass, PriceRange(1, 1))};
    career.push_back(arrayWithLength<ItemListing*>(cartographerTier2, 1));

    static ItemListing* cartographerTier3[] = {new ItemForEmeralds(Items::map, PriceRange(7, 11))};
    career.push_back(arrayWithLength<ItemListing*>(cartographerTier3, 1));

    static ItemListing* cartographerTier4[] = {
        new TreasureMapForEmeralds(PriceRange(12, 20), LargeFeature::MONUMENT, &MapDecoration::Type::TYPES[15]),
        new TreasureMapForEmeralds(PriceRange(16, 28), LargeFeature::MANSION, &MapDecoration::Type::TYPES[14])};
    career.push_back(arrayWithLength<ItemListing*>(cartographerTier4, 2));
    profession.push_back(career);
    career.clear();

    sTrades.push_back(profession);
    profession.clear();

    static ItemListing* clericTier1[] = {new EmeraldForItems(Items::rottenFlesh, PriceRange(36, 40)),
                                         new EmeraldForItems(Items::goldIngot, PriceRange(8, 10))};
    career.push_back(arrayWithLength<ItemListing*>(clericTier1, 2));

    static ItemListing* clericTier2[] = {
        new ItemForEmeralds(Items::redstone, PriceRange(-4, -1)),
        new ItemForEmeralds(ItemInstance(Items::dye, 1, DyeColor::BLUE->getItemData()), PriceRange(-2, -1))};
    career.push_back(arrayWithLength<ItemListing*>(clericTier2, 2));

    static ItemListing* clericTier3[] = {new ItemForEmeralds(Items::enderPearl, PriceRange(4, 7)),
                                         new ItemForEmeralds(Item::byBlock(Blocks::glowstone), PriceRange(-3, -1))};
    career.push_back(arrayWithLength<ItemListing*>(clericTier3, 2));

    static ItemListing* clericTier4[] = {new ItemForEmeralds(Items::experienceBottle, PriceRange(3, 11))};
    career.push_back(arrayWithLength<ItemListing*>(clericTier4, 1));
    profession.push_back(career);
    career.clear();

    sTrades.push_back(profession);
    profession.clear();

    static ItemListing* armorerTier1[] = {new EmeraldForItems(Items::coal, PriceRange(16, 24)),
                                          new ItemForEmeralds(Items::ironHelmet, PriceRange(4, 6))};
    career.push_back(arrayWithLength<ItemListing*>(armorerTier1, 2));

    static ItemListing* armorerTier2[] = {new EmeraldForItems(Items::ironIngot, PriceRange(7, 9)),
                                          new ItemForEmeralds(Items::ironChestplate, PriceRange(10, 14))};
    career.push_back(arrayWithLength<ItemListing*>(armorerTier2, 2));

    static ItemListing* armorerTier3[] = {new EmeraldForItems(Items::diamond, PriceRange(3, 4)),
                                          new EnchantedItemForEmeralds(Items::diamondChestplate, PriceRange(16, 19))};
    career.push_back(arrayWithLength<ItemListing*>(armorerTier3, 2));

    static ItemListing* armorerTier4[] = {new ItemForEmeralds(Items::chainmailBoots, PriceRange(5, 7)),
                                          new ItemForEmeralds(Items::chainmailLeggings, PriceRange(9, 11)),
                                          new ItemForEmeralds(Items::chainmailHelmet, PriceRange(5, 7)),
                                          new ItemForEmeralds(Items::chainmailChestplate, PriceRange(11, 15))};
    career.push_back(arrayWithLength<ItemListing*>(armorerTier4, 4));
    profession.push_back(career);
    career.clear();

    static ItemListing* weaponSmithTier1[] = {new EmeraldForItems(Items::coal, PriceRange(16, 24)),
                                              new ItemForEmeralds(Items::ironAxe, PriceRange(6, 8))};
    career.push_back(arrayWithLength<ItemListing*>(weaponSmithTier1, 2));

    static ItemListing* weaponSmithTier2[] = {new EmeraldForItems(Items::ironIngot, PriceRange(7, 9)),
                                              new EnchantedItemForEmeralds(Items::ironSword, PriceRange(9, 10))};
    career.push_back(arrayWithLength<ItemListing*>(weaponSmithTier2, 2));

    static ItemListing* weaponSmithTier3[] = {new EmeraldForItems(Items::diamond, PriceRange(3, 4)),
                                              new EnchantedItemForEmeralds(Items::diamondSword, PriceRange(12, 15)),
                                              new EnchantedItemForEmeralds(Items::diamondAxe, PriceRange(9, 12))};
    career.push_back(arrayWithLength<ItemListing*>(weaponSmithTier3, 3));
    profession.push_back(career);
    career.clear();

    static ItemListing* toolSmithTier1[] = {new EmeraldForItems(Items::coal, PriceRange(16, 24)),
                                            new EnchantedItemForEmeralds(Items::ironShovel, PriceRange(5, 7))};
    career.push_back(arrayWithLength<ItemListing*>(toolSmithTier1, 2));

    static ItemListing* toolSmithTier2[] = {new EmeraldForItems(Items::ironIngot, PriceRange(7, 9)),
                                            new EnchantedItemForEmeralds(Items::ironPickaxe, PriceRange(9, 11))};
    career.push_back(arrayWithLength<ItemListing*>(toolSmithTier2, 2));

    static ItemListing* toolSmithTier3[] = {new EmeraldForItems(Items::diamond, PriceRange(3, 4)),
                                            new EnchantedItemForEmeralds(Items::diamondPickaxe, PriceRange(12, 15))};
    career.push_back(arrayWithLength<ItemListing*>(toolSmithTier3, 2));
    profession.push_back(career);
    career.clear();

    sTrades.push_back(profession);
    profession.clear();

    static ItemListing* butcherTier1[] = {new EmeraldForItems(Items::porkchop, PriceRange(14, 18)),
                                          new EmeraldForItems(Items::chicken, PriceRange(14, 18))};
    career.push_back(arrayWithLength<ItemListing*>(butcherTier1, 2));

    static ItemListing* butcherTier2[] = {new EmeraldForItems(Items::coal, PriceRange(16, 24)),
                                          new ItemForEmeralds(Items::cookedPorkchop, PriceRange(-7, -5)),
                                          new ItemForEmeralds(Items::cookedChicken, PriceRange(-8, -6))};
    career.push_back(arrayWithLength<ItemListing*>(butcherTier2, 3));
    profession.push_back(career);
    career.clear();

    static ItemListing* leatherworkerTier1[] = {new EmeraldForItems(Items::leather, PriceRange(9, 12)),
                                                new ItemForEmeralds(Items::leatherLeggings, PriceRange(2, 4))};
    career.push_back(arrayWithLength<ItemListing*>(leatherworkerTier1, 2));

    static ItemListing* leatherworkerTier2[] = {
        new EnchantedItemForEmeralds(Items::leatherChestplate, PriceRange(7, 12))};
    career.push_back(arrayWithLength<ItemListing*>(leatherworkerTier2, 1));

    static ItemListing* leatherworkerTier3[] = {new ItemForEmeralds(Items::saddle, PriceRange(8, 10))};
    career.push_back(arrayWithLength<ItemListing*>(leatherworkerTier3, 1));
    profession.push_back(career);
    career.clear();

    sTrades.push_back(profession);
    profession.clear();

    sTrades.push_back(profession);
}

void Villager::addDataWalkers(DataFixerUpper* fixer)
{
    Mob::addDataWalkers(fixer, EntityType::VILLAGER);
    fixer->addWalker(DataFixTypes::eDataFixTypes_Entity,
                     (DataWalker*)new ItemListDataWalker(EntityType::VILLAGER, L"Inventory"));
    fixer->addWalker(DataFixTypes::eDataFixTypes_Entity,
                     (DataWalker*)new UniqueTypeWalker(EntityIO::getKey(EntityType::VILLAGER)));
}

uint64_t Villager::GetType()
{
    return EntityType::VILLAGER;
}

void Villager::defineSynchedData()
{
    AgableMob::defineSynchedData();
    mEntityData->createDateItem(DATA_PROFESSION, 0);
    mEntityData->createDateItem(DATA_CAREER, 0);
    mEntityData->createDateItem(DATA_TRADING, 0);
    mEntityData->createDateItem(DATA_SKIN_ID, 0);
    mEntityData->createDateItem(DATA_BIOME_ID, static_cast<int>(BIOME_PLAINS));
    mEntityData->createDateItem(DATA_R11_PROFESSION, 0);
    mEntityData->createDateItem(DATA_TRADE_TIER, 0);
    mEntityData->createDateItem(DATA_TRADE_XP, 0);
    mEntityData->createDateItem(DATA_INTERESTED, false);
    mEntityData->createDateItem(DATA_SLEEPING, false);
}

int Villager::getProfession()
{
    int profession = mEntityData->get(DATA_PROFESSION) % 6;

    if (profession < 0)
    {
        profession = 0;
    }

    return profession;
}

void Villager::setProfession(int profession)
{
    mEntityData->set(DATA_PROFESSION, profession, true);
}

unsigned int Villager::getCareer()
{
    return mEntityData->get(DATA_CAREER);
}

void Villager::setCareer(int career)
{
    mEntityData->set(DATA_CAREER, career, true);
}

unsigned int Villager::getTrading()
{
    return mEntityData->get(DATA_TRADING);
}

void Villager::setTrading(int trading)
{
    mEntityData->set(DATA_TRADING, trading, true);
}

bool Villager::isTrading()
{
    return mTradingPlayer.lock().get() != NULL;
}

std::wstring Villager::getDisplayName()
{
    if (hasCustomName())
    {
        return getCustomName();
    }

    if (useTradeTiers())
    {
        static const int names[PROFESSION_UNSKILLED] = {
            IDS_VILLAGER_ARMORER,   IDS_VILLAGER_BUTCHER,       IDS_VILLAGER_CARTOGRAPHER, IDS_VILLAGER_CLERIC,
            IDS_VILLAGER_FARMER,    IDS_VILLAGER_FISHERMAN,     IDS_VILLAGER_FLETCHER,     IDS_VILLAGER_LEATHERWORKER,
            IDS_VILLAGER_LIBRARIAN, IDS_VILLAGER_NITWIT,        IDS_VILLAGER_SHEPHERD,     IDS_VILLAGER_MASON,
            IDS_VILLAGER_TOOLSMITH, IDS_VILLAGER_WEAPONSMITH};
        int profession = getVillagerProfession();
        return L10N::GetString(profession < PROFESSION_UNSKILLED ? names[profession] : IDS_VILLAGER_UNSKILLED);
    }

    const wchar_t* name;

    switch (getProfession())
    {
    case 0:
        if (getCareer() == 1)
            name = L10N::GetString(IDS_VILLAGER_FARMER);
        else if (getCareer() == 2)
            name = L10N::GetString(IDS_VILLAGER_FISHERMAN);
        else if (getCareer() == 3)
            name = L10N::GetString(IDS_VILLAGER_SHEPHERD);
        else if (getCareer() == 4)
            name = L10N::GetString(IDS_VILLAGER_FLETCHER);
        else
            name = L10N::GetString(IDS_VILLAGER);
        break;
    case 1:
        if (getCareer() == 1)
            name = L10N::GetString(IDS_VILLAGER_LIBRARIAN);
        else if (getCareer() == 2)
            name = L10N::GetString(IDS_VILLAGER_CARTOGRAPHER);
        else
            name = L10N::GetString(IDS_VILLAGER);
        break;
    case 2:
        name = L10N::GetString(IDS_VILLAGER_CLERIC);
        break;
    case 3:
        if (getCareer() == 1)
            name = L10N::GetString(IDS_VILLAGER_ARMORER);
        else if (getCareer() == 2)
            name = L10N::GetString(IDS_VILLAGER_WEAPONSMITH);
        else if (getCareer() == 3)
            name = L10N::GetString(IDS_VILLAGER_TOOLSMITH);
        else
            name = L10N::GetString(IDS_VILLAGER);
        break;
    case 4:
        if (getCareer() == 1)
            name = L10N::GetString(IDS_VILLAGER_BUTCHER);
        else if (getCareer() == 2)
            name = L10N::GetString(IDS_VILLAGER_LEATHERWORKER);
        else
            name = L10N::GetString(IDS_VILLAGER);
        break;
    case 5:
        name = L10N::GetString(IDS_VILLAGER_NITWIT);
        break;
    default:
        name = L10N::GetString(IDS_VILLAGER);
        break;
    }

    return name;
}

void Villager::setTradingPlayer(const boost::shared_ptr<Player>& player)
{
    setTrading(player.get() != NULL);
    mTradingPlayer = boost::weak_ptr<Player>(player);
}

boost::shared_ptr<Player> Villager::getTradingPlayer()
{
    return mTradingPlayer.lock();
}

void Villager::increaseMerchantCareer()
{
    std::vector<std::vector<arrayWithLength<ItemListing*> > >& careers = sTrades[getProfession()];

    if (getCareer() != 0 && mCareerLevel != 0)
    {
        mCareerLevel++;
    }
    else
    {
        if (careers.empty())
        {
            setCareer(1);
            mCareerLevel = 1;
        }
        else
        {
            setCareer(mRandom->nextInt(careers.size()) + 1);
            mCareerLevel = 1;
        }
    }

    if (mOffers == NULL)
    {
        mOffers = new MerchantRecipeList();
    }

    unsigned int careerIndex = getCareer() - 1;
    unsigned int levelIndex = mCareerLevel - 1;

    if ((int)careerIndex < 0 || careerIndex >= careers.size())
    {
        return;
    }

    std::vector<arrayWithLength<ItemListing*> >& tiers = careers[careerIndex];

    if ((int)levelIndex < 0 || levelIndex >= tiers.size())
    {
        return;
    }

    arrayWithLength<ItemListing*> listings = tiers[levelIndex];

    for (unsigned int i = 0; i < listings.length; i++)
    {
        listings.data[i]->addMerchantRecipe(boost::dynamic_pointer_cast<Merchant>(shared_from_this()), mOffers,
                                            mRandom);
    }
}

MerchantRecipeList* Villager::getOffers(const boost::shared_ptr<Player>&)
{
    if (useTradeTiers())
    {
        if (mOffers == NULL)
        {
            mOffers = new MerchantRecipeList();
            addOffers114();
        }
        return mOffers;
    }

    if (mOffers == NULL)
    {
        increaseMerchantCareer();
    }

    return mOffers;
}

void Villager::overrideOffers(MerchantRecipeList*)
{
}

void Villager::notifyTrade(MerchantRecipe* recipe)
{
    if (useTradeTiers())
    {
        notifyTrade114(recipe);
        return;
    }

    recipe->increaseUses();
    mAmbientSoundTime = -getAmbientSoundInterval();
    playSound(SoundEvents::VILLAGER_YES, getSoundVolume(), getVoicePitch());
    int experience = mRandom->nextInt(4) + 3;

    if (recipe->getUses() == 1 || mRandom->nextInt(5) == 0)
    {
        mTimeUntilReset = 40;
        mWillingToBreed = true;
        mNeedsInitialization = true;

        boost::shared_ptr<Player> tradingPlayer = mTradingPlayer.lock();

        if (tradingPlayer != NULL)
        {
            mLastTradedPlayerName = tradingPlayer->getName();
        }
        else
        {
            mLastTradedPlayerName = L"";
        }

        experience += 5;
    }

    if (recipe->getBuyAItem()->getItem() == Items::emerald)
    {
        mRiches += recipe->getBuyAItem()->getCount();
    }

    if (recipe->shouldRewardExp())
    {
        boost::shared_ptr<ExperienceOrb> orb(new ExperienceOrb(mLevel, mX, mY + 0.5, mZ, experience));
        mLevel->addEntity(orb);
    }
}

void Villager::notifyTradeUpdated(const not_null_ptr<ItemInstance>& item)
{
    if (!mLevel->mIsClientSide && mAmbientSoundTime > 20 - getAmbientSoundInterval())
    {
        mAmbientSoundTime = -getAmbientSoundInterval();

        if (item->isEmpty())
        {
            playSound(SoundEvents::VILLAGER_NO, getSoundVolume(), getVoicePitch());
        }
        else
        {
            playSound(SoundEvents::VILLAGER_YES, getSoundVolume(), getVoicePitch());
        }
    }
}

bool Villager::isAvailableToTrade()
{
    return !mRemoved;
}

Level* Villager::getLevel()
{
    return mLevel;
}

BlockPos Villager::getPosition()
{
    return BlockPos(this);
}

MobGroupData* Villager::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                         bool randomProfession, const std::wstring&)
{
    data = Mob::finalizeMobSpawn(difficulty, data, L"");

    if (useTradeTiers())
    {
        finalizeVillagerSpawn(dynamic_cast<SpawningData*>(data));
        loadPersonalAiGoals();
        return data;
    }

    if (randomProfession)
    {
        setProfession(mLevel->mRandom->nextInt(6));
    }

    loadPersonalAiGoals();
    increaseMerchantCareer();
    return data;
}

MobGroupData* Villager::finalizeMobSpawn(const DifficultyInstance& difficulty, MobGroupData* data,
                                         const std::wstring& dataString)
{
    return finalizeMobSpawn(difficulty, data, true, dataString);
}

void Villager::setRewardPlayersInVillage()
{
    mRewardPlayersInVillage = true;
}

bool Villager::countFood(int multiplier)
{
    int profession = getProfession();

    for (unsigned int slot = 0; slot < mInventory->getContainerSize(); slot++)
    {
        not_null_ptr<ItemInstance> item = mInventory->getItem(slot);

        if (!item->isEmpty())
        {
            if ((item->getItem() == Items::bread && item->getCount() >= multiplier * 3)
                || (item->getItem() == Items::potato && item->getCount() >= multiplier * 12)
                || (item->getItem() == Items::carrot && item->getCount() >= multiplier * 12)
                || (item->getItem() == Items::beetroot && item->getCount() >= multiplier * 12))
            {
                return true;
            }

            if ((profession == 0 || useTradeTiers()) && item->getItem() == Items::wheat
                && item->getCount() >= multiplier * 9)
            {
                return true;
            }
        }
    }

    return false;
}

bool Villager::hasExcessFood()
{
    return countFood(2);
}

bool Villager::wantsMoreFood()
{
    bool farmer = getProfession() == 0;

    if (farmer)
    {
        return !countFood(5);
    }

    return !countFood(1);
}

SimpleContainer* Villager::getInventory()
{
    return mInventory;
}

void Villager::loadPersonalAiGoals()
{
    if (useTradeTiers())
        return;

    if (!mAdditionalTasksSet)
    {
        mAdditionalTasksSet = true;

        if (isBaby())
        {
            mGoalSelector.addGoal(8, new PlayGoal(this, 0.32), true);
        }
        else if (getProfession() == 0)
        {
            mGoalSelector.addGoal(6, new HarvestFarmBlockGoal(this, 0.6), true);
        }
    }
}

void Villager::grewUp()
{
    if (useTradeTiers())
    {
        if (!mLevel->mIsClientSide)
            fireEvent(L"minecraft:ageable_grow_up");
        AgableMob::grewUp();
        return;
    }

    if (getProfession() == 0)
    {
        mGoalSelector.addGoal(8, new HarvestFarmBlockGoal(this, 0.6), true);
    }

    AgableMob::grewUp();
}

void Villager::registerAttributes()
{
    Mob::registerAttributes();
    getAttribute(SharedMonsterAttributes::MOVEMENT_SPEED)->setBaseValue(0.5);
    if (useTradeTiers())
        getAttribute(SharedMonsterAttributes::FOLLOW_RANGE)->setBaseValue(128.0);
}

void Villager::registerGoals()
{
    if (useTradeTiers())
    {
        registerGoals114();
        return;
    }

    mGoalSelector.addGoal(0, new FloatGoal(this), true);
    mGoalSelector.addGoal(1, new AvoidEntityGoal(this, typeid(Zombie), 8.0f, 0.6, 0.6), true);
    mGoalSelector.addGoal(1, new AvoidEntityGoal(this, typeid(EvocationIllager), 12.0f, 0.8, 0.8), true);
    mGoalSelector.addGoal(1, new AvoidEntityGoal(this, typeid(VindicationIllager), 8.0f, 0.8, 0.8), true);
    mGoalSelector.addGoal(1, new AvoidEntityGoal(this, typeid(Vex), 8.0f, 0.6, 0.6), true);
    mGoalSelector.addGoal(1, new TradeWithPlayerGoal(this), true);
    mGoalSelector.addGoal(1, new LookAtTradingPlayerGoal(this), true);
    mGoalSelector.addGoal(2, new PanicGoal(this, 0.6), true);
    mGoalSelector.addGoal(2, new MoveIndoorsGoal(this), true);
    mGoalSelector.addGoal(3, new RestrictOpenDoorGoal(this), true);
    mGoalSelector.addGoal(4, new OpenDoorGoal(this, true), true);
    mGoalSelector.addGoal(5, new MoveTowardsRestrictionGoal(this, 0.6), true);
    mGoalSelector.addGoal(6, new MakeLoveGoal(this), true);
    mGoalSelector.addGoal(7, new TakeFlowerGoal(this), true);
    mGoalSelector.addGoal(8, new PlayGoal(this, 0.32), true);
    mGoalSelector.addGoal(9, new InteractGoal(this, typeid(Player), 3.0f, 1.0f), true);
    mGoalSelector.addGoal(9, new VillagerInteractGoal(this), true);
    mGoalSelector.addGoal(9, new WaterAvoidingRandomStrollGoal(this, 0.6), true);
    mGoalSelector.addGoal(10, new LookAtPlayerGoal(this, typeid(Mob), 8.0f), true);
}

void Villager::customServerAiStep()
{
    if (useTradeTiers())
    {
        if (getSharedFlag(FLAG_WOKEN) && !isSleeping())
            setSharedFlag(FLAG_WOKEN, false);
        Mob::customServerAiStep();
        return;
    }

    if (--mRandomTickDivider < 1)
    {
        BlockPos pos(shared_from_this());
        mLevel->getVillages()->queryUpdateAround(pos);
        mRandomTickDivider = mRandom->nextInt(50) + 70;
        boost::shared_ptr<Village> village = mLevel->getVillages()->getClosestVillage(pos, 32);
        mVillage = village;

        if (village == NULL)
        {
            clearRestriction();
        }
        else
        {
            restrictTo(*village->getCenter(), static_cast<int>(static_cast<float>(village->getRadius())));

            if (mRewardPlayersInVillage)
            {
                mRewardPlayersInVillage = false;
                village->rewardAllPlayers(5);
            }
        }
    }

    if (!isTrading() && mOffers == NULL && (getCareer() == 0 || mCareerLevel == 0))
    {
        increaseMerchantCareer();
    }

    if (!isTrading() && mTimeUntilReset > 0)
    {
        if (--mTimeUntilReset < 1)
        {
            if (mNeedsInitialization)
            {
                if (mOffers->size() != 0)
                {
                    for (MerchantRecipeList::iterator it = mOffers->begin(); it != mOffers->end(); ++it)
                    {
                        MerchantRecipe* recipe = *it;

                        if (recipe->isDeprecated())
                        {
                            recipe->increaseMaxUses(mRandom->nextInt(6) + mRandom->nextInt(6) + 2);
                        }
                    }
                }

                increaseMerchantCareer();
                mNeedsInitialization = false;

                boost::shared_ptr<Village> village = mVillage.lock();

                if (village != NULL && !mLastTradedPlayerName.empty())
                {
                    mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::VILLAGER_HAPPY, 0);
                    village->modifyStanding(mLastTradedPlayerName, 1);
                }
            }

            addEffect(new MobEffectInstance(MobEffects::REGENERATION, 200, 0), boost::shared_ptr<Entity>());
        }
    }

    Mob::customServerAiStep();
}

bool Villager::mobInteract(const boost::shared_ptr<Player>& player, InteractionHand::EInteractionHand hand)
{
    if (useTradeTiers() && isSleeping())
    {
        setSharedFlag(FLAG_WOKEN, true);
        return true;
    }

    not_null_ptr<ItemInstance> item = player->getItemInHand(hand);

    if (item->getItem() == Items::nameTag)
    {
        item->interactEnemy(player, boost::static_pointer_cast<LivingEntity>(shared_from_this()), hand);
        return true;
    }

    if (holdingSpawnEggOfClass(item, GetType()) || !isAlive() || isTrading() || isBaby())
    {
        return AgableMob::mobInteract(player, hand);
    }

    if (!mLevel->mIsClientSide)
    {
        if (useTradeTiers() && getOffers(player)->empty())
        {
            return AgableMob::mobInteract(player, hand);
        }

        if (mOffers == NULL || !mOffers->empty())
        {
            setTradingPlayer(player);

            if (mOffers == NULL)
            {
                increaseMerchantCareer();
            }

            if (useTradeTiers())
            {
                getOffers(player)->setSpecialPrice(player->hasEffect(MobEffects::HERO_OF_THE_VILLAGE) ? -4 : 0);
            }

            boost::shared_ptr<Merchant> merchant = boost::static_pointer_cast<Villager>(shared_from_this());

            if (hasCustomName())
            {
                player->openTrading(merchant, getCustomName(), getId());
            }
            else
            {
                player->openTrading(merchant, L"", getId());
            }
        }
        else
        {
            return AgableMob::mobInteract(player, hand);
        }
    }

    return true;
}

bool Villager::hurt(const DamageSource* source, float damage)
{
    if (source != NULL && dynamic_cast<const EntityDamageSource*>(source) != NULL)
    {
        boost::shared_ptr<Entity> attacker = source->getDirectEntity();

        if (eTYPE_DERIVED_FROM(EntityType::PLAYER, attacker->GetType())
            && !boost::static_pointer_cast<Player>(attacker)->isAllowedToAttackAnimals())
        {
            return false;
        }

        if (attacker != NULL && eTYPE_DERIVED_FROM(EntityType::ARROW, attacker->GetType()))
        {
            boost::shared_ptr<Arrow> arrow = boost::static_pointer_cast<Arrow>(attacker);

            if (arrow->mOwner != NULL && eTYPE_DERIVED_FROM(EntityType::PLAYER, arrow->mOwner->GetType())
                && !boost::static_pointer_cast<Player>(arrow->mOwner)->isAllowedToAttackAnimals())
            {
                return false;
            }
        }
    }

    bool hurt = LivingEntity::hurt(source, damage);
    if (hurt && useTradeTiers() && isSleeping())
        setSharedFlag(FLAG_WOKEN, true);
    return hurt;
}

unsigned int Villager::GetInteractTooltip(const EntityTooltipDataHolder& holder)
{
    int itemId = Item::getId(holder.m_pItemInstance->getItem());

    switch (itemId)
    {
    case ItemId::NAME_TAG:
    {
        if (!holder.m_pItemInstance->hasCustomHoverName())
        {
            return IDS_NONE;
        }

        int differs = !hasCustomName() || holder.m_pItemInstance->getHoverName().compare(getCustomName()) != 0;

        return differs ? IDS_TOOLTIPS_NAME : IDS_NONE;
    }
    case ItemId::SPAWN_EGG:
        if (SpawnEggItem::fjGetType(holder.m_pItemInstance) == EntityType::VILLAGER)
        {
            return IDS_TOOLTIPS_PLACE;
        }
        break;
    }

    if (useTradeTiers())
    {
        int profession = getVillagerProfession();
        return !isBaby() && profession != PROFESSION_NITWIT && profession != PROFESSION_UNSKILLED ? IDS_TOOLTIPS_TRADE
                                                                                                    : IDS_NONE;
    }

    if (!isBaby() && getProfession() != 5)
    {
        return IDS_TOOLTIPS_TRADE;
    }

    return IDS_NONE;
}

bool Villager::HideUseTooltips()
{
    if (useTradeTiers())
        return getVillagerProfession() == PROFESSION_NITWIT || getVillagerProfession() == PROFESSION_UNSKILLED;
    return getProfession() == 5;
}

void Villager::addAdditonalSaveData(CompoundTag* tag)
{
    AgableMob::addAdditonalSaveData(tag);
    if (useTradeTiers())
    {
        addAdditionalSaveData114(tag);
    }
    else
    {
        tag->putInt(std::wstring(L"Profession"), getProfession());
        tag->putInt(std::wstring(L"Career"), getCareer());
        tag->putInt(std::wstring(L"CareerLevel"), mCareerLevel);
    }
    tag->putInt(std::wstring(L"Riches"), mRiches);
    tag->putBoolean(std::wstring(L"Willing"), mWillingToBreed);

    if (mOffers != NULL)
    {
        tag->put(std::wstring(L"Offers"), mOffers->createTag());
    }

    ListTag* inventory = new ListTag();

    for (unsigned int slot = 0; slot < mInventory->getContainerSize(); slot++)
    {
        not_null_ptr<ItemInstance> item = mInventory->getItem(slot);

        if (!item->isEmpty())
        {
            inventory->add(item->save(new CompoundTag()));
        }
    }

    tag->put(std::wstring(L"Inventory"), inventory);
}

void Villager::readAdditionalSaveData(CompoundTag* tag)
{
    AgableMob::readAdditionalSaveData(tag);
    if (useTradeTiers())
    {
        readAdditionalSaveData114(tag);
    }
    else
    {
        setProfession(tag->getInt(L"Profession"));
        setCareer(tag->getInt(L"Career"));
        mCareerLevel = tag->getInt(L"CareerLevel");
    }
    mRiches = tag->getInt(L"Riches");
    mWillingToBreed = tag->getBoolean(L"Willing");

    if (!useTradeTiers())
        readOffers(tag);

    ListTag* inventory = tag->fjSafeGetListTag(L"Inventory", 10);

    for (int index = 0; index < inventory->size(); index++)
    {
        not_null_ptr<ItemInstance> item(new ItemInstance(inventory->getCompound(index)));

        if (!item->isEmpty())
        {
            mInventory->addItem(item);
        }
    }

    setCanPickUpLoot(true);
    loadPersonalAiGoals();
    if (useTradeTiers())
    {
        fireLoadEvents();
        readOffers(tag);
        int profession = getVillagerProfession();
        if (mOffers != NULL && mOffers->empty() && profession != PROFESSION_NITWIT
            && profession != PROFESSION_UNSKILLED)
        {
            delete mOffers;
            mOffers = NULL;
        }
    }
}

void Villager::readOffers(CompoundTag* tag)
{
    if (tag->contains(L"Offers"))
    {
        CompoundTag* offers = tag->getCompound(L"Offers");
        delete mOffers;
        mOffers = new MerchantRecipeList(offers);
    }
}

bool Villager::removeWhenFarAway()
{
    return false;
}

const SoundEvent* Villager::getAmbientSound()
{
    if (isTrading())
    {
        return SoundEvents::VILLAGER_TRADING;
    }

    return SoundEvents::VILLAGER_AMBIENT;
}

const SoundEvent* Villager::getHurtSound(const DamageSource*)
{
    return SoundEvents::VILLAGER_HURT;
}

const SoundEvent* Villager::getDeathSound()
{
    return SoundEvents::VILLAGER_DEATH;
}

bool Villager::isInLove()
{
    return mInLove;
}

void Villager::setInLove(bool inLove)
{
    mInLove = inLove;
}

void Villager::setChasing(bool chasing)
{
    mChasing = chasing;
}

bool Villager::isChasing()
{
    return mChasing;
}

void Villager::setLastHurtByMob(boost::shared_ptr<LivingEntity> attacker)
{
    LivingEntity::setLastHurtByMob(attacker);
#ifdef MINECRAFT_PC
    if (useTradeTiers())
        return;
#endif

    boost::shared_ptr<Village> village = mVillage.lock();

    if (village != NULL && attacker != NULL)
    {
        village->addAggressor(attacker);

        if (eTYPE_DERIVED_FROM(EntityType::PLAYER, attacker->GetType()))
        {
            int amount = -1;

            if (isBaby())
            {
                amount = -3;
            }

            village->modifyStanding(attacker->getName(), amount);

            if (isAlive())
            {
                mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::VILLAGER_ANGRY, 0);
            }
        }
    }
}

void Villager::die(const DamageSource* source)
{
#ifdef MINECRAFT_PC
    if (useTradeTiers())
    {
        Mob::die(source);
        return;
    }
#endif
    boost::shared_ptr<Village> village = mVillage.lock();

    if (village != NULL)
    {
        boost::shared_ptr<Entity> killer = source->getEntity();

        if (killer != NULL)
        {
            if (eTYPE_DERIVED_FROM(EntityType::PLAYER, killer->GetType()))
            {
                village->modifyStanding(killer->getName(), -2);
            }
            else if (eTYPE_DERIVED_FROM(EntityType::ENEMY, killer->GetType()))
            {
                village->resetNoBreedTimer();
            }
        }
        else
        {
            boost::shared_ptr<Player> player = mLevel->getNearestPlayer(shared_from_this(), 16.0, -1.0);

            if (player != NULL)
            {
                village->resetNoBreedTimer();
            }
        }
    }

    LivingEntity::die(source);
}

bool Villager::hasEnoughFoodToBreed()
{
    return countFood(1);
}

bool Villager::isWillingToBreed(bool consumeFood)
{
#ifdef MINECRAFT_PC
    if (useTradeTiers())
        return mWillingToBreed || (consumeFood && countFood(1));
#endif
    if (!mWillingToBreed && consumeFood && hasEnoughFoodToBreed())
    {
        for (unsigned int slot = 0; slot < mInventory->getContainerSize(); slot++)
        {
            not_null_ptr<ItemInstance> item = mInventory->getItem(slot);

            if (!item->isEmpty())
            {
                if (item->getItem() == Items::bread && item->getCount() >= 3)
                {
                    mInventory->removeItem(slot, 3);
                }
                else if ((item->getItem() == Items::potato || item->getItem() == Items::carrot)
                         && item->getCount() >= 12)
                {
                    mInventory->removeItem(slot, 12);
                }
                else
                {
                    continue;
                }

                mLevel->broadcastEntityEvent(shared_from_this(), EntityEvent::IN_LOVE_HEARTS, 0);
                mWillingToBreed = true;
                break;
            }
        }
    }

    return mWillingToBreed;
}

void Villager::setWillingToBreed(bool willing)
{
    mWillingToBreed = willing;
}

ResourceLocation* Villager::getDefaultLootTable()
{
    return &BuiltInLootTables::VILLAGER;
}

float Villager::getEyeHeight()
{
    if (useTradeTiers() && isSleeping())
        return mBbHeight * 0.5f;

    if (isBaby())
    {
        return 0.81f;
    }

    return 1.62f;
}

void Villager::addParticlesAroundSelf(const ParticleType* particle)
{
    for (int i = 0; i < 5; i++)
    {
        double xd = mRandom->nextGaussian() * 0.02;
        double yd = mRandom->nextGaussian() * 0.02;
        double zd = mRandom->nextGaussian() * 0.02;
        arrayWithLength<int> params;
        float xo = mRandom->nextFloat();
        float yo = mRandom->nextFloat();
        float zo = mRandom->nextFloat();
        mLevel->addParticle(particle, mX + (double)(xo * mBbWidth * 2.0f) - (double)mBbWidth,
                            mY + 1.0 + (double)(yo * mBbHeight), mZ + (double)(zo * mBbWidth * 2.0f) - (double)mBbWidth,
                            xd, yd, zd, params);
    }
}

void Villager::handleEntityEvent(unsigned char event, int data)
{
    switch (event)
    {
    case EntityEvent::LOVE_HEARTS:
        addParticlesAroundSelf(PARTICLE_HEART);
        break;
    case EntityEvent::VILLAGER_ANGRY:
        addParticlesAroundSelf(PARTICLE_ANGRY_VILLAGER);
        break;
    case EntityEvent::VILLAGER_HAPPY:
        addParticlesAroundSelf(PARTICLE_HAPPY_VILLAGER);
        break;
    default:
        Mob::handleEntityEvent(event, data);
        break;
    }
}

boost::shared_ptr<AgableMob> Villager::getBreedOffspring(boost::shared_ptr<AgableMob>)
{
    boost::shared_ptr<Villager> child(new Villager(mLevel));
    if (useTradeTiers())
        child->setAge(-24000);
    child->finalizeMobSpawn(mLevel->getCurrentDifficultyAt(BlockPos(child)), NULL, L"");
    return child;
}

bool Villager::canBeLeashed(const boost::shared_ptr<Player>&)
{
    return false;
}

void Villager::thunderHit(const LightningBolt*)
{
    if (mLevel->mIsClientSide)
    {
        return;
    }

    boost::shared_ptr<Witch> witch(new Witch(mLevel));
    witch->moveTo(mX, mY, mZ, mYRot, mXRot);
    witch->finalizeMobSpawn(mLevel->getCurrentDifficultyAt(BlockPos(witch)), NULL, L"");
    witch->setNoAi(isNoAi());

    if (hasCustomName())
    {
        witch->setCustomName(getCustomName(), getOwnerUUID(), wasNamedByRestrictedPlayer());
        witch->setCustomNameVisible(isCustomNameVisible());
    }

    mLevel->addEntity(witch);
    remove();
}

bool Villager::wantsItem(Item* item)
{
    return item == Items::bread || item == Items::potato || item == Items::carrot || item == Items::wheat
           || item == Items::wheatSeeds || item == Items::beetroot || item == Items::beetrootSeeds;
}

void Villager::pickUpItem(boost::shared_ptr<ItemEntity> itemEntity)
{
    not_null_ptr<ItemInstance> item = itemEntity->getItem();

    bool wanted = useTradeTiers() ? wantsShareable(item) : wantsItem(item->getItem());
    if (wanted)
    {
        not_null_ptr<ItemInstance> remainder = mInventory->addItem(item);

        if (remainder->isEmpty())
        {
            itemEntity->remove();
        }
        else
        {
            item->setCount(remainder->getCount());
        }
    }
}

bool Villager::hasFarmSeeds()
{
    for (unsigned int slot = 0; slot < mInventory->getContainerSize(); slot++)
    {
        not_null_ptr<ItemInstance> item = mInventory->getItem(slot);

        if (!item->isEmpty()
            && (item->getItem() == Items::wheatSeeds || item->getItem() == Items::potato
                || item->getItem() == Items::carrot || item->getItem() == Items::beetrootSeeds))
        {
            return true;
        }
    }

    return false;
}

bool Villager::setSlot(int slot, const not_null_ptr<ItemInstance>& item)
{
    if (Mob::setSlot(slot, item))
    {
        return true;
    }

    int index = slot - 300;

    if (index >= 0 && index < mInventory->getContainerSize())
    {
        mInventory->setItem(index, item);
        return true;
    }

    return false;
}

bool Villager::useTradeTiers()
{
#ifdef MINECRAFT_PC
    return PcUpdate114Enabled();
#else
    return false;
#endif
}

int Villager::getSkinId()
{
    return Mth::clamp(mEntityData->get(DATA_SKIN_ID), 0, SKIN_COUNT - 1);
}

int Villager::getBiomeId()
{
    return Mth::clamp(mEntityData->get(DATA_BIOME_ID), 0, BIOME_COUNT - 1);
}

int Villager::getVillagerProfession()
{
    return Mth::clamp(mEntityData->get(DATA_R11_PROFESSION), 0, PROFESSION_COUNT - 1);
}

const wchar_t* Villager::getVillagerProfessionName()
{
    static const wchar_t* const NAMES[PROFESSION_COUNT] = {
        L"armorer",       L"butcher",   L"cartographer", L"cleric",   L"farmer",    L"fisherman",   L"fletcher",
        L"leatherworker", L"librarian", L"nitwit",       L"shepherd", L"mason",     L"toolsmith",   L"weaponsmith",
        L"unskilled"};
    int profession = getVillagerProfession();
    return profession >= 0 && profession < PROFESSION_COUNT ? NAMES[profession] : L"";
}

bool Villager::hasTradeTiers()
{
    return useTradeTiers();
}

int Villager::getTradeTier()
{
    if (!useTradeTiers())
        return 0;
    return mEntityData->get(DATA_TRADE_TIER);
}

int Villager::getTradeExperience()
{
    if (!useTradeTiers())
        return 0;
    return mEntityData->get(DATA_TRADE_XP);
}

bool Villager::usesSecondRequest()
{
    int profession = mEntityData->get(DATA_R11_PROFESSION);
    return profession == PROFESSION_CARTOGRAPHER || profession == PROFESSION_FISHERMAN
           || profession == PROFESSION_FLETCHER || profession == PROFESSION_LIBRARIAN;
}

float Villager::getTradeProgress()
{
    int tier = getTradeTier();
    if (tier == 4)
        return 1.0f;
    MerchantRecipeList* offers = getOffers(boost::shared_ptr<Player>());
    int start = offers->getTierXpRequirement(tier);
    int end = offers->getTierXpRequirement(tier + 1);
    if (end == start)
        return 0.0f;
    return static_cast<float>(mEntityData->get(DATA_TRADE_XP) - start) / static_cast<float>(end - start);
}

void Villager::setVillagerProfession(int profession)
{
    mEntityData->set(DATA_R11_PROFESSION, profession, true);
    if (profession == PROFESSION_FARMER)
        setProfession(0);
    else if (profession == PROFESSION_NITWIT)
        setProfession(5);
    else
        setProfession(1);
}

class VillagerAvoidPredicate : public Predicate<boost::shared_ptr<Entity> >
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

void Villager::registerGoals114()
{
    mGoalSelector.addGoal(0, new FloatGoal(this), true);
    mGoalSelector.addGoal(0, new HideGoal(this, 0.8, 30.0f), true);
    mGoalSelector.addGoal(1, new TradeWithPlayerGoal(this), true);
    mGoalSelector.addGoal(2, new LookAtTradingPlayerGoal(this), true);
    mGoalSelector.addGoal(3, new PanicGoal(this, 0.6), true);
    mGoalSelector.addGoal(4, new OpenDoorGoal(this, true), true);
    mGoalSelector.addGoal(4, new AvoidEntityGoal(this, typeid(LivingEntity), new VillagerAvoidPredicate(), 8.0f, 0.6, 0.6),
                          true);
    mGoalSelector.addGoal(4, new PickupItemsGoal(this, false, 5, 0.5f, 2.0), true);
    mGoalSelector.addGoal(6, new MoveIndoorsGoal(this), true);
    mGoalSelector.addGoal(8, new LookAtPlayerGoal(this, typeid(Player), 8.0f, 0.02f, 360, 360), true);
    mGoalSelector.addGoal(9, new InteractGoal(this, typeid(Villager), 3.0f, 0.02f), true);
    mGoalSelector.addGoal(10, new MoveTowardsRestrictionGoal(this, 0.6), true);
    mGoalSelector.addGoal(10, new RandomStrollGoal(this, 0.6), true);

    static const wchar_t* const WORK = L"minecraft:schedule_work_pro_villager";
    static const wchar_t* const GATHER = L"minecraft:schedule_gather_villager";
    static const wchar_t* const HOME = L"minecraft:schedule_home_villager";
    static const wchar_t* const BED = L"minecraft:schedule_bed_villager";
    static const wchar_t* const WANDER = L"minecraft:schedule_wander_villager";
    static const wchar_t* const PLAY = L"minecraft:schedule_play_villager";
    static const int DAY_TIMES[10] = {0, 8000, 8000, 10000, 10000, 11000, 11000, 12000, 12000, 24000};
    static const wchar_t* const WORK_EVENTS[5] = {WORK, GATHER, WORK, HOME, BED};
    static const wchar_t* const BASIC_EVENTS[5] = {WANDER, GATHER, WANDER, HOME, BED};
    static const wchar_t* const FISHER_EVENTS[5] = {L"minecraft:schedule_work_fisher", GATHER,
                                                    L"minecraft:schedule_work_fisher", HOME, BED};
    static const wchar_t* const LIBRARIAN_EVENTS[5] = {L"minecraft:schedule_work_librarian", GATHER,
                                                       L"minecraft:schedule_work_librarian", HOME, BED};
    static const wchar_t* const FARMER_EVENTS[5] = {L"minecraft:schedule_work_farmer", GATHER,
                                                    L"minecraft:schedule_work_farmer", HOME, BED};
    static const int CHILD_TIMES[6] = {0, 11000, 11000, 12000, 12000, 24000};
    static const wchar_t* const CHILD_EVENTS[3] = {PLAY, HOME, BED};
    static const int JOBLESS_TIMES[8] = {0, 2000, 2000, 13000, 13000, 14000, 12000, 24000};
    static const wchar_t* const JOBLESS_EVENTS[4] = {BED, WANDER, HOME, BED};
    addGroupSchedule(GROUP_WORK_SCHEDULE, DAY_TIMES, WORK_EVENTS, 5);
    addGroupSchedule(GROUP_BASIC_SCHEDULE, DAY_TIMES, BASIC_EVENTS, 5);
    addGroupSchedule(GROUP_CHILD_SCHEDULE, CHILD_TIMES, CHILD_EVENTS, 3);
    addGroupSchedule(GROUP_JOBLESS_SCHEDULE, JOBLESS_TIMES, JOBLESS_EVENTS, 4);
    addGroupSchedule(GROUP_FISHER_SCHEDULE, DAY_TIMES, FISHER_EVENTS, 5);
    addGroupSchedule(GROUP_LIBRARIAN_SCHEDULE, DAY_TIMES, LIBRARIAN_EVENTS, 5);
    addGroupSchedule(GROUP_FARMER_SCHEDULE, DAY_TIMES, FARMER_EVENTS, 5);

    addGroupGoal(GROUP_WORK_VILLAGER, 7, new WorkGoal(this, 0.5, L"minecraft:resupply_trades"));
    addGroupGoal(GROUP_WORK_FISHER, 7, new WorkGoal(this, 0.5, L"minecraft:resupply_trades"));
    addGroupGoal(GROUP_WORK_FARMER, 7, new WorkGoal(this, 0.5, L"minecraft:resupply_trades"));
    addGroupGoal(GROUP_WORK_FARMER, 8, new HarvestFarmBlockGoal(this, 0.5));
    addGroupGoal(GROUP_WORK_LIBRARIAN, 7, new WorkGoal(this, 0.5, L"minecraft:resupply_trades"));
    addGroupGoal(GROUP_WORK_LIBRARIAN, 8, new InspectBookshelfGoal(this, 0.6, 0.8f, 4, 3, 0));
    addGroupGoal(GROUP_PLAY, 8, new PlayGoal(this, 0.32));
    addGroupGoal(GROUP_GATHER, 7, new MingleGoal(this, 30, 10, 0.5f, 2.0f, typeid(Villager)));
    addGroupGoal(GROUP_BED, 3, new SleepGoal(this, 0.6, 0.3f, 1.0f, 0.6f, 10.0f));
    addGroupGoal(GROUP_WANDER, 9, new ExploreOutskirtsGoal(this, 200, 0.6f, 6.0f));

    for (int profession = 0; profession < PROFESSION_COUNT; ++profession)
    {
        if (profession != PROFESSION_NITWIT && profession != PROFESSION_UNSKILLED)
            addGroupGoal(GROUP_PROFESSION + profession, 5, new TradeInterestGoal(this, 6.0f, 45.0f, 1.0f, 2.0f, 2.0f));
    }
    addGroupGoal(GROUP_BABY, 9, new TakeFlowerGoal(this));
    addGroupGoal(GROUP_ADULT, 5, new MakeLoveGoal(this));
    addGroupGoal(GROUP_ADULT, 6, new ReceiveLoveGoal(this));

    static const int PEASANT_GROUPS[2] = {GROUP_WORK_FARMER, GROUP_BEHAVIOR_PEASANT};
    for (int i = 0; i < 2; ++i)
    {
        int group = PEASANT_GROUPS[i];
        addGroupShareable(group, Items::bread, 3, 6, NULL);
        addGroupShareable(group, Items::carrot, 60, 4, NULL);
        addGroupShareable(group, Items::potato, 60, 24, NULL);
        addGroupShareable(group, Items::beetroot, 60, 24, NULL);
        addGroupShareable(group, Items::wheatSeeds, 64, 64, NULL);
        addGroupShareable(group, Items::wheat, 45, 18, Items::bread);
    }
    addGroupShareable(GROUP_WORK_FARMER, Items::beetrootSeeds, 64, 64, NULL);
    addGroupShareable(GROUP_BEHAVIOR_NON_PEASANT, Items::bread, 3, 6, NULL);
    addGroupShareable(GROUP_BEHAVIOR_NON_PEASANT, Items::carrot, 12, 24, NULL);
    addGroupShareable(GROUP_BEHAVIOR_NON_PEASANT, Items::potato, 12, 24, NULL);
    addGroupShareable(GROUP_BEHAVIOR_NON_PEASANT, Items::beetroot, 12, 24, NULL);
}

void Villager::addGroupShareable(int group, Item* item, int wantAmount, int surplusAmount, Item* craftInto)
{
    ShareableItem entry;
    entry.mItem = item;
    entry.mWantAmount = wantAmount;
    entry.mSurplusAmount = surplusAmount;
    entry.mCraftInto = craftInto;
    mGroupShareables[group].push_back(entry);
}

void Villager::addGroupGoal(int group, int priority, Goal* goal)
{
    GroupGoal entry;
    entry.mPriority = priority;
    entry.mGoal = goal;
    mGroupGoals[group].push_back(entry);
}

void Villager::addGroupSchedule(int group, const int* times, const wchar_t* const* events, int count)
{
    ScheduleComponent* schedule = new ScheduleComponent(this, 10);
    for (int i = 0; i < count; ++i)
        schedule->addEntry(times[i * 2], times[i * 2 + 1], events[i]);
    mGroupSchedules[group] = schedule;
}

void Villager::addGroup(int group)
{
    mGroups |= 1ULL << group;
    for (size_t i = 0; i < mGroupGoals[group].size(); ++i)
    {
        mGoalSelector.removeGoal(mGroupGoals[group][i].mGoal);
        mGoalSelector.addGoal(mGroupGoals[group][i].mPriority, mGroupGoals[group][i].mGoal, false);
    }
    if (mGroupSchedules[group] != NULL)
    {
        mSchedule = mGroupSchedules[group];
        mSchedule->reset();
    }
    if (!mGroupShareables[group].empty())
        mShareables = &mGroupShareables[group];
    if (group >= GROUP_PROFESSION && group < GROUP_PROFESSION + PROFESSION_COUNT)
        setVillagerProfession(group - GROUP_PROFESSION);
    else if (group >= GROUP_PREFER && group < GROUP_PREFER + PROFESSION_COUNT)
        setSpawnPreferredProfession(group - GROUP_PREFER);
    if (group >= GROUP_PROFESSION && group < GROUP_PROFESSION + PROFESSION_COUNT
        && group != GROUP_PROFESSION + PROFESSION_NITWIT)
    {
        delete mOffers;
        mOffers = NULL;
    }
}

void Villager::removeGroup(int group)
{
    mGroups &= ~(1ULL << group);
    for (size_t i = 0; i < mGroupGoals[group].size(); ++i)
        mGoalSelector.removeGoal(mGroupGoals[group][i].mGoal);
    if (mGroupSchedules[group] != NULL)
        mSchedule = NULL;
    if (!mGroupShareables[group].empty())
        mShareables = NULL;
}

void Villager::changeGroups(const int* removes, const int* adds)
{
    for (; *removes >= 0; ++removes)
        removeGroup(*removes);
    for (; *adds >= 0; ++adds)
        addGroup(*adds);
}

bool Villager::fireGroupEvent(const std::wstring& event)
{
    static const int NONE[1] = {-1};
    static const int LEAVE_CHILDHOOD[3] = {GROUP_BABY, GROUP_CHILD_SCHEDULE, -1};
    static const int TAKE_JOB[5] = {GROUP_CHILD_SCHEDULE, GROUP_BABY, GROUP_JOB_SPECIFIC_GOALS, GROUP_TRADE_COMPONENTS,
                                    -1};
    static const int SCHEDULE_GOALS[6] = {GROUP_PLAY, GROUP_BED, GROUP_WANDER, GROUP_GATHER, GROUP_HOME, -1};
    static const wchar_t* const NAMES[PROFESSION_COUNT] = {
        L"armorer",       L"butcher",   L"cartographer", L"cleric",   L"farmer",    L"fisherman",   L"fletcher",
        L"leatherworker", L"librarian", L"nitwit",       L"shepherd", L"mason",     L"toolsmith",   L"weaponsmith",
        L"unskilled"};

    for (int profession = 0; profession < PROFESSION_COUNT; ++profession)
    {
        if (event != std::wstring(L"4j:spawn_") + NAMES[profession])
            continue;
        if (profession == PROFESSION_NITWIT)
        {
            int adds[4] = {GROUP_PROFESSION + profession, GROUP_BEHAVIOR_PEASANT, GROUP_JOBLESS_SCHEDULE, -1};
            changeGroups(NONE, adds);
        }
        else if (profession == PROFESSION_UNSKILLED)
        {
            int adds[4] = {GROUP_PROFESSION + profession, GROUP_BEHAVIOR_PEASANT, GROUP_BASIC_SCHEDULE, -1};
            changeGroups(NONE, adds);
        }
        else
        {
            int adds[5] = {GROUP_PROFESSION + profession, GROUP_BEHAVIOR_PEASANT, GROUP_BASIC_SCHEDULE,
                           GROUP_PREFER + profession, -1};
            changeGroups(NONE, adds);
        }
        return true;
    }
    if (event == L"4j:spawn_adult")
    {
        int adds[2] = {GROUP_ADULT, -1};
        changeGroups(NONE, adds);
        return true;
    }
    if (event == L"4j:spawn_baby")
    {
        int adds[4] = {GROUP_PROFESSION + PROFESSION_UNSKILLED, GROUP_BABY, GROUP_CHILD_SCHEDULE, -1};
        changeGroups(NONE, adds);
        return true;
    }

    static const int FARMER_SET[5] = {PROFESSION_FARMER, PROFESSION_FISHERMAN, PROFESSION_SHEPHERD,
                                      PROFESSION_FLETCHER, PROFESSION_MASON};
    static const int LIBRARIAN_SET[2] = {PROFESSION_LIBRARIAN, PROFESSION_CARTOGRAPHER};
    static const int CLERIC_SET[1] = {PROFESSION_CLERIC};
    static const int ARMORER_SET[3] = {PROFESSION_ARMORER, PROFESSION_WEAPONSMITH, PROFESSION_TOOLSMITH};
    static const int BUTCHER_SET[2] = {PROFESSION_BUTCHER, PROFESSION_LEATHERWORKER};
    const int* set = NULL;
    int count = 0;
    int weight = 0;
    bool peasant = false;
    if (event == L"minecraft:spawn_farmer")
    {
        set = FARMER_SET;
        count = 5;
        weight = 5;
        peasant = true;
    }
    else if (event == L"minecraft:spawn_librarian")
    {
        set = LIBRARIAN_SET;
        count = 2;
        weight = 20;
    }
    else if (event == L"minecraft:spawn_cleric")
    {
        set = CLERIC_SET;
        count = 1;
    }
    else if (event == L"minecraft:spawn_armorer")
    {
        set = ARMORER_SET;
        count = 3;
        weight = 6;
    }
    else if (event == L"minecraft:spawn_butcher")
    {
        set = BUTCHER_SET;
        count = 2;
        weight = 10;
    }
    if (set != NULL)
    {
        int choice = 0;
        if (weight > 0)
            choice = mRandom->nextInt(weight * count) / weight;
        int profession = set[choice];
        int plan = profession == PROFESSION_MASON ? GROUP_WORK_SCHEDULE : GROUP_BASIC_SCHEDULE;
        int adds[6] = {GROUP_ADULT, GROUP_PROFESSION + profession,
                       peasant ? GROUP_BEHAVIOR_PEASANT : GROUP_BEHAVIOR_NON_PEASANT, plan, GROUP_PREFER + profession,
                       -1};
        changeGroups(LEAVE_CHILDHOOD, adds);
        return true;
    }

    if (event == L"minecraft:ageable_grow_up")
    {
        if (mRandom->nextInt(100) < 10)
        {
            int adds[5] = {GROUP_ADULT, GROUP_PROFESSION + PROFESSION_NITWIT, GROUP_BEHAVIOR_PEASANT,
                           GROUP_JOBLESS_SCHEDULE, -1};
            changeGroups(LEAVE_CHILDHOOD, adds);
        }
        else
        {
            int adds[5] = {GROUP_ADULT, GROUP_PROFESSION + PROFESSION_UNSKILLED, GROUP_BEHAVIOR_PEASANT,
                           GROUP_BASIC_SCHEDULE, -1};
            changeGroups(LEAVE_CHILDHOOD, adds);
        }
        return true;
    }

    if (event == L"minecraft:become_unskilled")
    {
        int adds[5] = {GROUP_BASIC_SCHEDULE, GROUP_ADULT, GROUP_PROFESSION + PROFESSION_UNSKILLED, GROUP_BEHAVIOR_PEASANT,
                       -1};
        changeGroups(TAKE_JOB, adds);
        return true;
    }
    for (int profession = 0; profession < PROFESSION_COUNT; ++profession)
    {
        if (profession == PROFESSION_NITWIT || profession == PROFESSION_UNSKILLED)
            continue;
        std::wstring name = profession == PROFESSION_SHEPHERD ? L"sheperd" : NAMES[profession];
        if (event != L"minecraft:become_" + name)
            continue;
        int plan = profession == PROFESSION_FARMER      ? GROUP_FARMER_SCHEDULE
                   : profession == PROFESSION_FISHERMAN ? GROUP_FISHER_SCHEDULE
                   : profession == PROFESSION_LIBRARIAN ? GROUP_LIBRARIAN_SCHEDULE
                                                        : GROUP_WORK_SCHEDULE;
        int adds[5] = {plan, GROUP_PROFESSION + profession, GROUP_ADULT,
                       profession == PROFESSION_FARMER ? -1 : GROUP_BEHAVIOR_NON_PEASANT, -1};
        changeGroups(TAKE_JOB, adds);
        return true;
    }

    struct ScheduleEvent
    {
        const wchar_t* mName;
        int mGroup;
    };
    static const ScheduleEvent SCHEDULE_EVENTS[9] = {
        {L"minecraft:schedule_wander_villager", GROUP_WANDER},
        {L"minecraft:schedule_gather_villager", GROUP_GATHER},
        {L"minecraft:schedule_home_villager", GROUP_HOME},
        {L"minecraft:schedule_bed_villager", GROUP_BED},
        {L"minecraft:schedule_play_villager", GROUP_PLAY},
        {L"minecraft:schedule_work_pro_villager", GROUP_WORK_VILLAGER},
        {L"minecraft:schedule_work_farmer", GROUP_WORK_FARMER},
        {L"minecraft:schedule_work_fisher", GROUP_WORK_FISHER},
        {L"minecraft:schedule_work_librarian", GROUP_WORK_LIBRARIAN}};
    for (int i = 0; i < 9; ++i)
    {
        if (event != SCHEDULE_EVENTS[i].mName)
            continue;
        int removes[7];
        int removeCount = 0;
        for (int j = 0; SCHEDULE_GOALS[j] >= 0; ++j)
        {
            if (SCHEDULE_GOALS[j] != SCHEDULE_EVENTS[i].mGroup)
                removes[removeCount++] = SCHEDULE_GOALS[j];
        }
        if (SCHEDULE_EVENTS[i].mGroup != GROUP_WORK_VILLAGER)
            removes[removeCount++] = GROUP_JOB_SPECIFIC_GOALS;
        removes[removeCount] = -1;
        int adds[2] = {SCHEDULE_EVENTS[i].mGroup, -1};
        changeGroups(removes, adds);
        return true;
    }

    return event == L"minecraft:entity_transformed" || event == L"minecraft:entity_born";
}

void Villager::fireEvent(const std::wstring& event)
{
    if (!useTradeTiers() || mLevel->mIsClientSide)
        return;
    fireGroupEvent(event);
}

void Villager::fireLoadEvents()
{
    static const wchar_t* const NAMES[PROFESSION_COUNT] = {
        L"armorer",       L"butcher",   L"cartographer", L"cleric",   L"farmer",    L"fisherman",   L"fletcher",
        L"leatherworker", L"librarian", L"nitwit",       L"shepherd", L"mason",     L"toolsmith",   L"weaponsmith",
        L"unskilled"};
    if (isBaby())
        fireEvent(L"4j:spawn_baby");
    else if (getVillagerProfession() == PROFESSION_SHEPHERD)
        fireEvent(L"minecraft:become_sheperd");
    else if (getVillagerProfession() == PROFESSION_NITWIT)
    {
        fireEvent(L"4j:spawn_adult");
        fireEvent(L"4j:spawn_nitwit");
    }
    else
        fireEvent(std::wstring(L"minecraft:become_") + NAMES[getVillagerProfession()]);
}

Villager::SpawningData::SpawningData(bool baby, bool jobless, int villageType)
    : mBaby(baby),
      mJobless(jobless),
      mVillageType(villageType)
{
}

void Villager::finalizeVillagerSpawn(const SpawningData* data)
{
    mEntityData->set(DATA_SKIN_ID, mRandom->nextInt(SKIN_COUNT), true);
    if (mRandom->nextInt(100) < 5 || (data != NULL && data->mBaby))
        setAge(-24000);
    else if (data != NULL && data->mJobless)
    {
        int profession = mRandom->nextBoolean() ? PROFESSION_UNSKILLED : PROFESSION_NITWIT;
        mEntityData->set(DATA_R11_PROFESSION, profession, true);
    }
    else
        mEntityData->set(DATA_R11_PROFESSION, mRandom->nextInt(PROFESSION_UNSKILLED), true);
    if (data != NULL && !data->mBaby)
        setBiomeFromVillageType(data->mVillageType);
    else
        setBiomeFromLevel();
    fireSpawnEvents();
}

void Villager::setBiomeFromVillageType(int villageType)
{
    int biomeId = BIOME_PLAINS;
    switch (villageType)
    {
    case 1:
        biomeId = BIOME_DESERT;
        break;
    case 6:
        biomeId = BIOME_SNOW;
        break;
    case 7:
        biomeId = BIOME_JUNGLE;
        break;
    case 13:
        biomeId = BIOME_SAVANNA;
        break;
    case 15:
        biomeId = BIOME_SWAMP;
        break;
    case 16:
        biomeId = BIOME_TAIGA;
        break;
    }
    mEntityData->set(DATA_BIOME_ID, biomeId, true);
}

void Villager::fireSpawnEvents()
{
    static const wchar_t* const NAMES[PROFESSION_COUNT] = {
        L"armorer",       L"butcher",   L"cartographer", L"cleric",   L"farmer",    L"fisherman",   L"fletcher",
        L"leatherworker", L"librarian", L"nitwit",       L"shepherd", L"mason",     L"toolsmith",   L"weaponsmith",
        L"unskilled"};
    if (isBaby())
    {
        fireEvent(L"4j:spawn_baby");
        return;
    }
    fireEvent(L"4j:spawn_adult");
    fireEvent(std::wstring(L"4j:spawn_") + NAMES[getVillagerProfession()]);
}

void Villager::tick()
{
    AgableMob::tick();
    if (mSchedule != NULL && !mLevel->mIsClientSide)
        mSchedule->tick();
}

bool Villager::isSleeping()
{
    if (!useTradeTiers())
        return AgableMob::isSleeping();
    return mEntityData->get(DATA_SLEEPING);
}

void Villager::setSleeping(bool sleeping)
{
    mEntityData->set(DATA_SLEEPING, sleeping, true);
}

void Villager::setSpawnPreferredProfession(int profession)
{
    static const wchar_t* names[PROFESSION_COUNT] = {
        L"armorer",       L"butcher",   L"cartographer", L"cleric",   L"farmer",    L"fisherman",   L"fletcher",
        L"leatherworker", L"librarian", NULL,            L"shepherd", L"mason",     L"toolsmith",   L"weaponsmith",
        NULL};
    if (mDweller != NULL && profession >= 0 && profession < PROFESSION_COUNT && names[profession] != NULL)
        mDweller->setPreferredProfession(names[profession]);
}

DwellerComponent* Villager::getDweller()
{
    return mDweller;
}

void Villager::setBiomeFromLevel()
{
    Biome* biome = mLevel->getBiome(BlockPos(this));
    int biomeId = BIOME_PLAINS;
    if (dynamic_cast<DesertBiome*>(biome) != NULL)
        biomeId = BIOME_DESERT;
    else if (dynamic_cast<IceBiome*>(biome) != NULL)
        biomeId = BIOME_SNOW;
    else if (dynamic_cast<JungleBiome*>(biome) != NULL)
        biomeId = BIOME_JUNGLE;
    else if (dynamic_cast<SavannaBiome*>(biome) != NULL)
        biomeId = BIOME_SAVANNA;
    else if (dynamic_cast<SwampBiome*>(biome) != NULL)
        biomeId = BIOME_SWAMP;
    else if (dynamic_cast<TaigaBiome*>(biome) != NULL)
        biomeId = BIOME_TAIGA;
    else if (biome != NULL && biome->getTemperatureCategory() == Biome::eTemperatureCategory_Cold)
        biomeId = BIOME_SNOW;
    mEntityData->set(DATA_BIOME_ID, biomeId, true);
}

void Villager::addOffers114()
{
    VillagerTrades::addOffers(this, getVillagerProfession(), mOffers, mRandom);
}

void Villager::notifyTrade114(MerchantRecipe* recipe)
{
    recipe->increaseUses();
    mAmbientSoundTime = -getAmbientSoundInterval();
    playSound(getTradingPlayer() == NULL ? SoundEvents::VILLAGER_TRADING : SoundEvents::VILLAGER_YES,
              getSoundVolume(), getVoicePitch());
    int experience = mRandom->nextInt(4) + 3;

    if (!mLevel->mIsClientSide && getTradeTier() < 5)
    {
        int tradeXp = mEntityData->get(DATA_TRADE_XP) + recipe->getTraderExp();
        mEntityData->set(DATA_TRADE_XP, tradeXp, true);
        mEntityData->set(DATA_TRADE_TIER, getOffers(boost::shared_ptr<Player>())->getTierForXp(tradeXp), true);
    }

#ifdef MINECRAFT_PC
    boost::shared_ptr<Player> trader = getTradingPlayer();
    if (recipe->isDiscounted() && trader != NULL)
        trader->awardStat(GenericStats::buyLowSellHigh(), GenericStats::param_noArgs());
#endif

    if (recipe->getBuyAItem()->getItem() == Items::emerald)
        mRiches += recipe->getBuyAItem()->getCount();

    if (recipe->shouldRewardExp())
    {
        boost::shared_ptr<ExperienceOrb> orb(new ExperienceOrb(mLevel, mX, mY + 0.5, mZ, experience));
        mLevel->addEntity(orb);
    }
}

void Villager::resupplyTrades()
{
    if (mOffers == NULL)
        return;
    for (MerchantRecipeList::iterator it = mOffers->begin(); it != mOffers->end(); ++it)
    {
        (*it)->updateDemand();
        (*it)->resetUses();
        (*it)->updatePrice(0);
    }
}

void Villager::addAdditionalSaveData114(CompoundTag* tag)
{
    tag->putInt(L"SkinId", mEntityData->get(DATA_SKIN_ID));
    tag->putInt(L"BiomeId", mEntityData->get(DATA_BIOME_ID));
    tag->putInt(L"r11Profession", mEntityData->get(DATA_R11_PROFESSION));
    tag->putInt(L"TradeTierLevel", mEntityData->get(DATA_TRADE_TIER));
    tag->putInt(L"TradeXp", mEntityData->get(DATA_TRADE_XP));
}

void Villager::readAdditionalSaveData114(CompoundTag* tag)
{
    int profession = tag->getInt(L"r11Profession");
    int biome = tag->getInt(L"BiomeId");
    if (!tag->contains(L"r11Profession") && tag->contains(L"Profession"))
    {
        int oldProfession = tag->getInt(L"Profession");
        int career = tag->getInt(L"Career");
        biome = BIOME_PLAINS;
        switch (oldProfession)
        {
        case 0:
            profession = career == 2 ? PROFESSION_FISHERMAN
                         : career == 3 ? PROFESSION_SHEPHERD
                         : career == 4 ? PROFESSION_FLETCHER
                                       : PROFESSION_FARMER;
            break;
        case 1:
            profession = career == 2 ? PROFESSION_CARTOGRAPHER : PROFESSION_LIBRARIAN;
            break;
        case 2:
            profession = PROFESSION_CLERIC;
            break;
        case 3:
            profession = career == 2 ? PROFESSION_WEAPONSMITH
                         : career == 3 ? PROFESSION_TOOLSMITH
                                       : PROFESSION_ARMORER;
            break;
        case 4:
            profession = career == 2 ? PROFESSION_LEATHERWORKER : PROFESSION_BUTCHER;
            break;
        default:
            profession = PROFESSION_NITWIT;
            break;
        }
    }
    mEntityData->set(DATA_SKIN_ID, tag->getInt(L"SkinId"), true);
    mEntityData->set(DATA_BIOME_ID, biome, true);
    mEntityData->set(DATA_TRADE_TIER, tag->getInt(L"TradeTierLevel"), true);
    mEntityData->set(DATA_TRADE_XP, tag->getInt(L"TradeXp"), true);
    setVillagerProfession(Mth::clamp(profession, 0, PROFESSION_COUNT - 1));
}

void Villager::setInterested(bool interested)
{
    mEntityData->set(DATA_INTERESTED, interested, true);
}

void Villager::updateModelAnimation()
{
    AgableMob::updateModelAnimation();
    if (mEntityData->get(DATA_INTERESTED))
    {
        if (mInterestAnimation < 1.0f)
            mInterestAnimation = Mth::clamp(mInterestAnimation + 0.5f, 0.0f, 1.0f);
    }
    else if (mInterestAnimation > 0.0f)
    {
        mInterestAnimation = Mth::clamp(mInterestAnimation - 0.5f, 0.0f, 1.0f);
    }
}

float Villager::getInterestAnimation()
{
    return mInterestAnimation;
}

int Villager::getLevelBadge()
{
    static const int badges[4] = {1, 1, 1, 2};
    int tier = mEntityData->get(DATA_TRADE_TIER);
    return tier >= 1 && tier <= 4 ? badges[tier - 1] : 0;
}

void Villager::setVillagerData(int profession, int biome, int skin)
{
    mEntityData->set(DATA_BIOME_ID, biome, true);
    mEntityData->set(DATA_SKIN_ID, skin, true);
    mEntityData->set(DATA_R11_PROFESSION, Mth::clamp(profession, 0, PROFESSION_COUNT - 1), true);
    fireSpawnEvents();
}

const std::wstring& Villager::getLovePartner()
{
    return mLovePartner;
}

void Villager::setLovePartner(const std::wstring& id)
{
    mLovePartner = id;
    setSharedFlag(FLAG_LOVE_PARTNER, !id.empty());
}

bool Villager::hasLovePartner()
{
    return !mLovePartner.empty();
}

boost::shared_ptr<Entity> Villager::getLovePartnerEntity()
{
    ServerLevel* level = dynamic_cast<ServerLevel*>(mLevel);
    if (level == NULL || mLovePartner.empty())
        return boost::shared_ptr<Entity>();
    return level->getEntityByUUID(mLovePartner);
}

bool Villager::isLover()
{
    return mLover;
}

void Villager::setLover(bool lover)
{
    mLover = lover;
}

void Villager::stopAllGoals()
{
    mGoalSelector.stopAllGoals();
}

void Villager::eatFoodToBreed()
{
    for (unsigned int slot = 0; slot < mInventory->getContainerSize(); slot++)
    {
        not_null_ptr<ItemInstance> item = mInventory->getItem(slot);
        if (item->isEmpty())
            continue;
        if (item->getItem() == Items::bread && item->getCount() >= 3)
        {
            item->shrink(3);
            return;
        }
        if ((item->getItem() == Items::carrot || item->getItem() == Items::potato || item->getItem() == Items::beetroot)
            && item->getCount() >= 12)
        {
            item->shrink(12);
            return;
        }
    }
}

void Villager::finalizeBabySpawn(const DifficultyInstance& difficulty)
{
    Mob::finalizeMobSpawn(difficulty, NULL, L"");
    SpawningData data(true, false, 0);
    finalizeVillagerSpawn(&data);
    loadPersonalAiGoals();
}

RaidComponent* Villager::getRaidComponent()
{
    return mRaid;
}

bool Villager::hasShareables()
{
    return mShareables != NULL;
}

bool Villager::wantsShareable(const not_null_ptr<ItemInstance>& item)
{
    if (mShareables == NULL)
        return false;
    for (size_t i = 0; i < mShareables->size(); ++i)
    {
        if ((*mShareables)[i].mItem == item->getItem())
            return true;
    }
    return false;
}
