#include "game/item/ShieldItem.hpp"

#include "game/core/BehaviorRegistry.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/EntityType.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/ArmorItem.hpp"
#include "game/item/BannerItem.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DispenserBlock.hpp"
#include "game/world/block/ShieldItem_ItemPropertyFunction.hpp"
#include "game/world/generation/Player.hpp"

ShieldItem::ShieldItem() : Item()
{
    setAllowOffhand(true);
    mMaxStackSize = 1;
    setMaxDamage(336);
    addProperty(ResourceLocation(L"blocking"), new ShieldItem_ItemPropertyFunction());
    DispenserBlock::DISPENSER_REGISTRY.add(this, ArmorItem::DISPENSE_ITEM_BEHAVIOR);
}

bool ShieldItem::mineBlock(not_null_ptr<ItemInstance> itemInstance, Level* level, const BlockState* state,
                           const BlockPos& pos, boost::shared_ptr<LivingEntity> entity)
{
    if (state->getDestroySpeed(level, pos) != 0.0f)
        itemInstance->hurtAndBreak(2, entity);
    return true;
}

void ShieldItem::inventoryTick(not_null_ptr<ItemInstance> itemInstance, Level* level, boost::shared_ptr<Entity> entity,
                               int, bool selected)
{
    if (level->mIsClientSide || (entity->GetType() & EntityType::PLAYER) != EntityType::PLAYER)
        return;

    boost::shared_ptr<Player> player = boost::static_pointer_cast<Player>(entity);
    bool stamp;
    if (itemInstance->getShieldDownTime() == level->getGameTime())
    {
        if (selected)
            stamp = player->isShieldRaised();
        else
            stamp = player->getOffhandItem().get() == itemInstance.get() && player->isShieldRaised();
    }
    else
    {
        if (selected)
            stamp = !player->isShieldRaised();
        else if (player->getOffhandItem().get() == itemInstance.get())
            stamp = !player->isShieldRaised();
        else
            stamp = true;
    }

    if (stamp)
        itemInstance->setShieldDownTime(level->getGameTime());
}

int ShieldItem::getUseAnimation(not_null_ptr<const ItemInstance>) const
{
    return UseAnim_block;
}

int ShieldItem::getUseDuration(not_null_ptr<ItemInstance>)
{
    return 72000;
}

void ShieldItem::appendHoverText(not_null_ptr<ItemInstance> itemInstance, boost::shared_ptr<Player>,
                                 std::vector<HtmlString>* lines, bool)
{
    BannerItem::appendHoverTextFromBannerBlockEntityTag(itemInstance, lines);
}

bool ShieldItem::isFoil(not_null_ptr<ItemInstance> itemInstance)
{
    return itemInstance->isEnchanted();
}

bool ShieldItem::isValidRepairItem(not_null_ptr<ItemInstance> itemInstance, not_null_ptr<ItemInstance> repairItem)
{
    if (repairItem->getItem() == Item::byBlock(Blocks::planks))
        return true;
    return Item::isValidRepairItem(itemInstance, repairItem);
}

bool ShieldItem::canBlock(const DamageSource* source)
{
    boost::shared_ptr<Entity> attacker = source->getEntity();
    if (attacker == NULL || (attacker->GetType() & EntityType::LIVING_ENTITY) != EntityType::LIVING_ENTITY)
        return source->isExplosion() || source->isProjectile();

    unsigned long long type = attacker->GetType();
    if ((type & EntityType::GUARDIAN) == EntityType::GUARDIAN || type == EntityType::ELDER_GUARDIAN)
        return false;
    return !(source == DamageSource::POISON && type == EntityType::PUFFERFISH);
}
