#include "game/world/block/ShieldItem_ItemPropertyFunction.hpp"

#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/ItemInstance.hpp"

float ShieldItem_ItemPropertyFunction::call(not_null_ptr<ItemInstance> itemInstance, Level*,
                                            boost::shared_ptr<LivingEntity> entity)
{
    if (entity == NULL || !entity->isUsingItem())
        return 0.0f;
    return entity->getUseItem().get() == itemInstance.get() ? 1.0f : 0.0f;
}
