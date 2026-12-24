#include "game/item/SetBannerDetailsFunction.hpp"

#include "game/data/CompoundTag.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/not_null_ptr.hpp"
#include "game/world/block/BannerBlockEntity.hpp"
#include "game/world/block/BlockItem.hpp"

SetBannerDetailsFunction::SetBannerDetailsFunction(std::vector<LootItemCondition*>* conditions, int type)
    : LootItemFunction(conditions), mType(type)
{
}

not_null_ptr<ItemInstance> SetBannerDetailsFunction::apply(const not_null_ptr<ItemInstance>& itemInstance, Random*,
                                                           LootTableContext&)
{
    if (!itemInstance->isEmpty())
    {
        CompoundTag* tag = static_cast<CompoundTag*>(itemInstance->getOrCreateTagElement(BlockItem::BLOCK_ENTITY_TAG));
        tag->putInt(BannerBlockEntity::TAG_TYPE, mType);
    }
    return itemInstance;
}
