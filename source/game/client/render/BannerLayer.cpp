#include "game/client/render/BannerLayer.hpp"

#include "game/client/render/BannerRenderer.hpp"
#include "game/client/render/BlockEntityRenderDispatcher.hpp"
#include "game/core/EquipmentSlot.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/ItemTransforms.hpp"
#include "game/item/Items.hpp"
#include "game/core/EntityType.hpp"

void BannerLayer::render(boost::shared_ptr<LivingEntity>& entity, float, float, float, float, float, float, float,
                         bool)
{
    not_null_ptr<ItemInstance> item = entity->getItemSlot(EquipmentSlot::HEAD);
    if (item->getItem() != Items::banner)
        return;

    GlStateManager::pushMatrix();
    GlStateManager::translatef(-0.375f, -0.5f, 0.6875f);
    GlStateManager::rotatef(180.0f, 0.0f, 1.0f, 0.0f);
    GlStateManager::scalef(1.5833334f, -1.5833334f, -1.5833334f);
    ItemTransforms::apply(ItemTransforms::getTransforms(item.get(), entity.get())->getTransform(ItemTransforms::FIXED),
                          false);
    BannerRenderer* renderer = static_cast<BannerRenderer*>(
        BlockEntityRenderDispatcher::instance->getRenderer(BlockEntityType::BANNER));
    renderer->renderIllagerBanner(0.0, 0.0, 0.0, true, 1.0f, true);
    GlStateManager::popMatrix();
}

bool BannerLayer::colorsOnDamage()
{
    return false;
}
