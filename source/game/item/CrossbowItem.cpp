#include "game/item/CrossbowItem.hpp"
#include "game/core/StringIds.hpp"
#include "game/core/EntityType.hpp"

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/core/GenericStats.hpp"
#include "game/core/IconRegister.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/data/Tag.hpp"
#include "game/entity/mob/FireworksRocketEntity.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/projectile/AbstractRotatedItemProjectile.hpp"
#include "game/entity/projectile/Arrow.hpp"
#include "game/entity/projectile/ArrowItem.hpp"
#include "game/item/BowItem.hpp"
#include "game/item/EnchantmentHelper.hpp"
#include "game/item/Enchantments.hpp"
#include "game/item/FireworksItem.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/ItemTooltipDataHolder.hpp"
#include "game/util/Random.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/Level.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/generation/Player.hpp"

static const std::wstring TAG_CHARGED = L"Charged";
static const std::wstring TAG_CHARGED_PROJECTILES = L"ChargedProjectiles";
static const std::wstring TAG_CHARGED_ITEM = L"chargedItem";
static const std::wstring TAG_CHARGE_AMOUNT = L"chargeamout";

static const std::wstring ICON_NAMES[6] = {L"crossbow",       L"crossbow_pull_0", L"crossbow_pull_1",
                                           L"crossbow_pull_2", L"crossbow_arrow",  L"crossbow_firework"};

static CompoundTag* getOrCreateTag(not_null_ptr<ItemInstance> itemInstance)
{
    if (!itemInstance->hasTag())
        itemInstance->setTag(new CompoundTag());
    return itemInstance->getTag();
}

CrossbowItem::CrossbowItem() : Item()
{
    mMaxStackSize = 1;
    setMaxDamage(464);
    for (int i = 0; i < 6; ++i)
        mIcons[i] = NULL;
    mIconProgress = 0.0f;
    mStartSoundPlayed = false;
    mMiddleSoundPlayed = false;
    mEndSoundPlayed = false;
}

bool CrossbowItem::isCharged(not_null_ptr<ItemInstance> itemInstance)
{
    CompoundTag* tag = itemInstance->getTag();
    if (tag != NULL && tag->getBoolean(TAG_CHARGED))
        return true;
    return itemInstance->getItem() == Items::crossbow && hasChargedItem(itemInstance);
}

void CrossbowItem::setCharged(not_null_ptr<ItemInstance> itemInstance, bool charged)
{
    getOrCreateTag(itemInstance)->putBoolean(TAG_CHARGED, charged);
}

int CrossbowItem::getChargeDuration(not_null_ptr<ItemInstance> itemInstance)
{
    int quickCharge = EnchantmentHelper::getItemEnchantmentLevel(Enchantments::QUICK_CHARGE, itemInstance);
    return quickCharge == 0 ? 25 : 25 - 5 * quickCharge;
}

float CrossbowItem::getPowerForTime(int ticks, not_null_ptr<ItemInstance> itemInstance)
{
    float power = static_cast<float>(ticks) / static_cast<float>(getChargeDuration(itemInstance));
    return power < 1.0f ? power : 1.0f;
}

not_null_ptr<ItemInstance> CrossbowItem::findProjectile(boost::shared_ptr<Player> player)
{
    return static_cast<BowItem*>(Items::bow)->findProjectile(player);
}

not_null_ptr<ItemInstance> CrossbowItem::getFireworkInHand(boost::shared_ptr<Player> player)
{
    not_null_ptr<ItemInstance> offhand = player->getOffhandItem();
    if (!offhand->isEmpty() && dynamic_cast<FireworksItem*>(offhand->getItem()) != NULL)
        return offhand;
    not_null_ptr<ItemInstance> mainHand = player->getMainHandItem();
    if (!mainHand->isEmpty() && dynamic_cast<FireworksItem*>(mainHand->getItem()) != NULL)
        return mainHand;
    return ItemInstance::EMPTY;
}

std::vector<not_null_ptr<ItemInstance> > CrossbowItem::getChargedProjectiles(not_null_ptr<ItemInstance> itemInstance)
{
    std::vector<not_null_ptr<ItemInstance> > projectiles;
    CompoundTag* tag = itemInstance->getTag();
    if (tag != NULL && tag->contains(TAG_CHARGED_PROJECTILES, Tag::TAG_LIST))
    {
        ListTag* list = tag->getList(TAG_CHARGED_PROJECTILES, Tag::TAG_COMPOUND);
        for (int i = 0; i < list->size(); ++i)
            projectiles.push_back(not_null_ptr<ItemInstance>(new ItemInstance(list->getCompound(i))));
    }
    if (projectiles.empty() && hasChargedItem(itemInstance))
        projectiles.push_back(getChargedItem(itemInstance));
    return projectiles;
}

void CrossbowItem::addChargedProjectile(not_null_ptr<ItemInstance> crossbow, not_null_ptr<ItemInstance> projectile)
{
    CompoundTag* tag = getOrCreateTag(crossbow);
    ListTag* list;
    if (tag->contains(TAG_CHARGED_PROJECTILES, Tag::TAG_LIST))
        list = tag->getList(TAG_CHARGED_PROJECTILES, Tag::TAG_COMPOUND);
    else
        list = new ListTag();
    list->add(projectile->save(new CompoundTag()));
    tag->put(TAG_CHARGED_PROJECTILES, list);
}

void CrossbowItem::loadProjectile(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow,
                                  not_null_ptr<ItemInstance> projectile, bool isCopy)
{
    not_null_ptr<ItemInstance> loaded = ItemInstance::EMPTY;
    if (player->mAbilities.mInstabuild || isCopy)
    {
        loaded = projectile->copy();
    }
    else
    {
        loaded = projectile->split(1);
        if (projectile->isEmpty())
            player->mInventory->removeItem(projectile);
    }
    addChargedProjectile(crossbow, loaded);
}

void CrossbowItem::loadProjectiles(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow)
{
    not_null_ptr<ItemInstance> firework = getFireworkInHand(player);
    bool instabuild = player->mAbilities.mInstabuild;
    bool multishot = EnchantmentHelper::getItemEnchantmentLevel(Enchantments::MULTISHOT, crossbow) != 0;
    not_null_ptr<ItemInstance> projectile = firework->isEmpty() ? findProjectile(player) : firework;
    int count = multishot ? 3 : 1;
    not_null_ptr<ItemInstance> copy = projectile->copy();
    for (int i = 0; i < count; ++i)
    {
        if (i != 0)
            projectile = copy->copy();
        if (instabuild && projectile->isEmpty())
        {
            projectile = not_null_ptr<ItemInstance>(new ItemInstance(Items::arrow));
            copy = projectile->copy();
        }
        loadProjectile(player, crossbow, projectile, i != 0);
    }
    setChargedItem(crossbow, projectile);
}

InteractionResultHolder CrossbowItem::use(Level* level, boost::shared_ptr<Player> player,
                                          InteractionHand::EInteractionHand hand)
{
    not_null_ptr<ItemInstance> itemInstance = player->getItemInHand(hand);
    bool noFirework = getFireworkInHand(player)->isEmpty();
    bool noArrows = findProjectile(player)->isEmpty();

    if (isCharged(itemInstance))
    {
        performShooting(level, player, itemInstance);
        setCharged(itemInstance, false);
        mIconProgress = 0.0f;
        setChargeAmount(itemInstance, 0);
        return InteractionResultHolder(InteractionResult::eInteractionResult_Success, itemInstance);
    }

    if (!player->mAbilities.mInstabuild && noArrows && noFirework)
        return InteractionResultHolder(InteractionResult::eInteractionResult_Fail, itemInstance);

    if (!isCharged(itemInstance))
    {
        mStartSoundPlayed = false;
        mMiddleSoundPlayed = false;
        mEndSoundPlayed = false;
        mIconProgress = 0.0f;
        player->startUsingItem(hand);
    }
    return InteractionResultHolder(InteractionResult::eInteractionResult_Success, itemInstance);
}

void CrossbowItem::releaseUsing(not_null_ptr<ItemInstance> itemInstance, Level* level,
                                boost::shared_ptr<LivingEntity> entity, int timeLeft)
{
    if ((entity->GetType() & EntityType::PLAYER) != EntityType::PLAYER)
        return;

    if (!isCharged(itemInstance))
    {
        float power = getPowerForTime(getUseDuration(itemInstance) - timeLeft, itemInstance);
        if (power >= 1.0f && !isCharged(itemInstance))
        {
            loadProjectiles(boost::static_pointer_cast<Player>(entity), itemInstance);
            setCharged(itemInstance, true);
        }
        else
        {
            setChargeAmount(itemInstance, 0);
        }
    }
    mIconProgress = 0.0f;
}

void CrossbowItem::useTimeDepleted(not_null_ptr<ItemInstance> itemInstance, Level* level,
                                   boost::shared_ptr<LivingEntity> entity)
{
    releaseUsing(itemInstance, level, entity, 0);
}

void CrossbowItem::onUseTick(boost::shared_ptr<LivingEntity> entity, Level* level,
                             not_null_ptr<ItemInstance> itemInstance, int remainingTicks)
{
    if (level->mIsClientSide)
        return;

    int quickCharge = EnchantmentHelper::getItemEnchantmentLevel(Enchantments::QUICK_CHARGE, itemInstance);
    const SoundEvent* startSound = SoundEvents::CROSSBOW_LOADING_START;
    if (quickCharge == 1)
        startSound = SoundEvents::CROSSBOW_QUICK_CHARGE_START;
    else if (quickCharge == 2)
        startSound = SoundEvents::CROSSBOW_QUICK_CHARGE_MIDDLE;
    else if (quickCharge == 3)
        startSound = SoundEvents::CROSSBOW_QUICK_CHARGE_END;
    const SoundEvent* middleSound = quickCharge == 0 ? SoundEvents::CROSSBOW_LOADING_MIDDLE : NULL;
    const SoundEvent* endSound = quickCharge == 0 ? SoundEvents::CROSSBOW_LOADING_END : NULL;

    float progress = static_cast<float>(getUseDuration(itemInstance) - remainingTicks)
                     / static_cast<float>(getChargeDuration(itemInstance));
    if (progress < 0.2f)
    {
        mStartSoundPlayed = false;
        mMiddleSoundPlayed = false;
        mEndSoundPlayed = false;
    }
    if (progress >= 0.2f && !mStartSoundPlayed)
    {
        mStartSoundPlayed = true;
        level->playSound(boost::shared_ptr<Player>(), entity->mX, entity->mY, entity->mZ, startSound,
                         SoundSource::eSoundSource_Players, 1.0f, 1.0f, 16.0f);
    }
    if (middleSound != NULL && progress >= 0.5f && !mMiddleSoundPlayed)
    {
        mMiddleSoundPlayed = true;
        level->playSound(boost::shared_ptr<Player>(), entity->mX, entity->mY, entity->mZ, middleSound,
                         SoundSource::eSoundSource_Players, 1.0f, 1.0f, 16.0f);
    }
    if (endSound != NULL && progress >= 0.9f && !mEndSoundPlayed)
    {
        mEndSoundPlayed = true;
        level->playSound(boost::shared_ptr<Player>(), entity->mX, entity->mY, entity->mZ, endSound,
                         SoundSource::eSoundSource_Players, 1.0f, 1.0f, 16.0f);
    }
}

void CrossbowItem::performShooting(Level* level, boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow)
{
    std::vector<not_null_ptr<ItemInstance> > projectiles = getChargedProjectiles(crossbow);
    for (unsigned int i = 0; i < projectiles.size(); ++i)
    {
        if (projectiles[i]->isEmpty())
            continue;
        if (i == 0)
            shootProjectile(level, player, crossbow, projectiles[i], player->mYRot, false);
        else if (i == 1)
            shootProjectile(level, player, crossbow, projectiles[i], player->mYRot - 10.0f, true);
        else if (i == 2)
            shootProjectile(level, player, crossbow, projectiles[i], player->mYRot + 10.0f, true);
    }
    afterShot(player, crossbow);
}

void CrossbowItem::shootProjectile(Level* level, boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow,
                                   not_null_ptr<ItemInstance> projectile, float yRot, bool isCopy)
{
    if (shootFirework(level, player, crossbow, projectile, yRot))
        return;
    if (projectile->isEmpty())
        return;

    bool creativeArrow = player->mAbilities.mInstabuild && projectile->getItem() == Items::arrow;
    if (!level->mIsClientSide)
    {
        ArrowItem* arrowItem = dynamic_cast<ArrowItem*>(projectile->getItem()) != NULL
                                   ? static_cast<ArrowItem*>(projectile->getItem())
                                   : static_cast<ArrowItem*>(Items::arrow);
        boost::shared_ptr<Arrow> arrow = arrowItem->createArrow(level, projectile, player);
        arrow->shootFromRotation(player, player->mXRot, yRot, 0.0f, 3.15f, 1.0f);
        arrow->setCritArrow(true);
        arrow->setShotFromCrossbow(true);
        int piercing = EnchantmentHelper::getItemEnchantmentLevel(Enchantments::PIERCING, crossbow);
        if (piercing > 0)
            arrow->setPierceLevel(static_cast<unsigned char>(piercing));
        crossbow->hurtAndBreak(1, player);
        if (creativeArrow || isCopy
            || (player->mAbilities.mInstabuild
                && (projectile->getItem() == Items::spectralArrow || projectile->getItem() == Items::tippedArrow)))
        {
            arrow->setPickup(AbstractRotatedItemProjectile::ePickup_CreativeOnly);
        }
        level->addEntity(arrow);
    }

    float pitch = 1.0f / (random->nextFloat() * 0.5f + 1.8f) + (random->nextBoolean() ? 0.63f : 0.43f);
    level->playSound(boost::shared_ptr<Player>(), player->mX, player->mY, player->mZ, SoundEvents::CROSSBOW_SHOOT,
                     SoundSource::eSoundSource_Players, 1.0f, pitch, 16.0f);
}

bool CrossbowItem::shootFirework(Level* level, boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow,
                                 not_null_ptr<ItemInstance> projectile, float yRot)
{
    if (projectile->getItem() != Items::fireworks || projectile->isEmpty())
        return false;

    if (!level->mIsClientSide)
    {
        boost::shared_ptr<FireworksRocketEntity> rocket(new FireworksRocketEntity(
            level, player->mX, player->mY + player->getEyeHeight() - 0.15, player->mZ, projectile, true));
        rocket->shootFromCrossbow(player, yRot, 1.0f);
        crossbow->hurtAndBreak(3, player);
        level->addEntity(rocket);
        level->playSound(boost::shared_ptr<Player>(), player->mX, player->mY, player->mZ, SoundEvents::CROSSBOW_SHOOT,
                         SoundSource::eSoundSource_Players, 1.0f, 1.0f, 16.0f);
    }
    afterShot(player, crossbow);
    return true;
}

void CrossbowItem::afterShot(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow)
{
    player->awardStat(GenericStats::itemsUsed(this), GenericStats::param_itemsUsed(player, crossbow));
    CompoundTag* tag = crossbow->getTag();
    if (tag != NULL)
        tag->put(TAG_CHARGED_PROJECTILES, new ListTag());
    clearChargedItem(crossbow);
}

void CrossbowItem::inventoryTick(not_null_ptr<ItemInstance> itemInstance, Level*, boost::shared_ptr<Entity>, int,
                                 bool selected)
{
    if (!selected && mIconProgress > 0.0f && getChargeAmount(itemInstance) > 0)
        setChargeAmount(itemInstance, 0);
}

int CrossbowItem::getUseAnimation(not_null_ptr<const ItemInstance>) const
{
    return UseAnim_crossbow;
}

int CrossbowItem::getUseDuration(not_null_ptr<ItemInstance> itemInstance)
{
    if (isCharged(itemInstance))
        return 72000;
    int quickCharge = EnchantmentHelper::getItemEnchantmentLevel(Enchantments::QUICK_CHARGE, itemInstance);
    return quickCharge == 0 ? 28 : 28 - 5 * quickCharge;
}

int CrossbowItem::getEnchantmentValue()
{
    return 1;
}

unsigned int CrossbowItem::GetUseTooltip(const ItemTooltipDataHolder& tooltipData)
{
    boost::shared_ptr<MultiplayerLocalPlayer> player = tooltipData.m_pPlayer;
    bool charged = isCharged(player->getMainHandItem()) || isCharged(player->getOffhandItem());
    if (charged || player->mAbilities.mInstabuild || player->mInventory->hasResource(Items::arrow)
        || player->mInventory->hasResource(Items::tippedArrow))
    {
        return charged ? IDS_TOOLTIPS_RELEASE_BOW : IDS_TOOLTIPS_DRAW_BOW;
    }
    return getFireworkInHand(player)->isEmpty() ? IDS_NONE : IDS_TOOLTIPS_DRAW_BOW;
}

void CrossbowItem::registerIcons(IconRegister* iconRegister)
{
    Item::registerIcons(iconRegister);
    for (int i = 0; i < 6; ++i)
        mIcons[i] = iconRegister->registerIcon(ICON_NAMES[i]);
}

TextureAtlasSprite* CrossbowItem::getLayerIcon(int, int, not_null_ptr<ItemInstance> itemInstance)
{
    return getCurrentIcon(itemInstance, boost::shared_ptr<LivingEntity>());
}

TextureAtlasSprite* CrossbowItem::getIcon(not_null_ptr<ItemInstance> itemInstance)
{
    return getCurrentIcon(itemInstance, boost::shared_ptr<LivingEntity>());
}

int CrossbowItem::GetOverrideCount()
{
    return 0;
}

int CrossbowItem::GetOverrideCountColour()
{
    return -1;
}

TextureAtlasSprite* CrossbowItem::GetOverrideCountIcon(not_null_ptr<ItemInstance> itemInstance)
{
    return getCurrentIcon(itemInstance, boost::shared_ptr<LivingEntity>());
}

bool CrossbowItem::allowsRepeatUse()
{
    return false;
}

TextureAtlasSprite* CrossbowItem::getCurrentIcon(not_null_ptr<ItemInstance> itemInstance,
                                                 boost::shared_ptr<LivingEntity> entity)
{
    bool drawing = entity != NULL && entity->getUseItem().get() == itemInstance.get();
    if (!drawing && !hasChargedItem(itemInstance) && getChargeAmount(itemInstance) < 1 && !isCharged(itemInstance))
        return mIcons[0];
    if (isCharged(itemInstance))
        return getChargedIcon(itemInstance, entity);

    float amount = static_cast<float>(getChargeAmount(itemInstance)) / 127.0f;
    if (drawing)
    {
        int ticks = entity->getTicksUsingItem();
        if (ticks <= 0)
            return mIcons[0];
        float progress = static_cast<float>(ticks) / static_cast<float>(getChargeDuration(itemInstance));
        if (progress >= mIconProgress)
        {
            float value = amount > progress ? amount : progress;
            mIconProgress = value < 1.0f ? value : 1.0f;
            setChargeAmount(itemInstance, static_cast<int>(mIconProgress * 127.0f));
        }
        if (mIconProgress >= 1.0f)
            return getChargedIcon(itemInstance, entity);
        return mIcons[static_cast<int>(mIconProgress * 4.0f)];
    }
    if (amount <= 0.0f)
        return mIcons[0];
    if (amount >= 1.0f)
        return getChargedIcon(itemInstance, entity);
    return mIcons[static_cast<int>(amount * 4.0f)];
}

TextureAtlasSprite* CrossbowItem::getChargedIcon(not_null_ptr<ItemInstance> itemInstance,
                                                 boost::shared_ptr<LivingEntity> entity)
{
    std::vector<not_null_ptr<ItemInstance> > projectiles = getChargedProjectiles(itemInstance);
    if (!projectiles.empty())
        return projectiles[0]->getItem() == Items::fireworks ? mIcons[5] : mIcons[4];

    if (entity == NULL || (entity->GetType() & EntityType::PLAYER) != EntityType::PLAYER)
        return mIcons[3];
    boost::shared_ptr<Player> player = boost::static_pointer_cast<Player>(entity);
    if (!getFireworkInHand(player)->isEmpty())
        return mIcons[5];
    if (!findProjectile(player)->isEmpty() || player->mAbilities.mInstabuild)
        return mIcons[4];
    return mIcons[3];
}

bool CrossbowItem::hasChargedItem(not_null_ptr<ItemInstance> itemInstance)
{
    CompoundTag* tag = itemInstance->getTag();
    return tag != NULL && tag->contains(TAG_CHARGED_ITEM, Tag::TAG_COMPOUND);
}

not_null_ptr<ItemInstance> CrossbowItem::getChargedItem(not_null_ptr<ItemInstance> itemInstance)
{
    if (!hasChargedItem(itemInstance))
        return ItemInstance::EMPTY;
    return not_null_ptr<ItemInstance>(new ItemInstance(itemInstance->getTag()->getCompound(TAG_CHARGED_ITEM)));
}

void CrossbowItem::setChargedItem(not_null_ptr<ItemInstance> itemInstance, not_null_ptr<ItemInstance> projectile)
{
    CompoundTag* charged = new CompoundTag();
    charged->putString(L"id", Item::itemRegistry.getKey(projectile->getItem()).toString());
    charged->putByte(L"Count", static_cast<unsigned char>(projectile->getCount()));
    charged->putShort(L"Damage", static_cast<short>(projectile->getAuxValue()));
    getOrCreateTag(itemInstance)->put(TAG_CHARGED_ITEM, charged);
}

void CrossbowItem::clearChargedItem(not_null_ptr<ItemInstance> itemInstance)
{
    if (hasChargedItem(itemInstance))
        itemInstance->getTag()->remove(TAG_CHARGED_ITEM);
}

int CrossbowItem::getChargeAmount(not_null_ptr<ItemInstance> itemInstance)
{
    CompoundTag* tag = itemInstance->getTag();
    if (tag == NULL || !tag->contains(TAG_CHARGE_AMOUNT))
        return 0;
    return tag->getInt(TAG_CHARGE_AMOUNT);
}

void CrossbowItem::setChargeAmount(not_null_ptr<ItemInstance> itemInstance, int amount)
{
    getOrCreateTag(itemInstance)->putInt(TAG_CHARGE_AMOUNT, amount);
}
