#include "game/client/render/CampfireRenderer.hpp"

#include "game/client/render/ItemRenderer.hpp"
#include "game/item/ItemTransforms.hpp"
#include "game/core/Direction.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Minecraft.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/CampfireBlock.hpp"
#include "game/world/block/CampfireBlockEntity.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/TypedBoxed.hpp"

void CampfireRenderer::render(boost::shared_ptr<BlockEntity> blockEntity, double x, double y, double z, float, int,
                              bool, float, bool)
{
    boost::shared_ptr<CampfireBlockEntity> campfire = boost::static_pointer_cast<CampfireBlockEntity>(blockEntity);
    Block* block = campfire->getBlock();
    if (block != Blocks::campfire)
        return;
    const Direction* facing = block->getBlockState(campfire->getData())->getValue(CampfireBlock::FACING);
    float cx = (float)x + 0.5f;
    float cy = (float)y + 0.44921875f;
    float cz = (float)z + 0.5f;

    for (int slot = 0; slot < CampfireBlockEntity::SLOTS; slot++)
    {
        not_null_ptr<ItemInstance> item = campfire->getItem(slot);
        if (item->isEmpty())
            continue;
        GlStateManager::pushMatrix();
        GlStateManager::translatef(cx, cy, cz);
        const Direction* side = Direction::from2DDataValue((facing->get2DDataValue() + slot) % 4);
        GlStateManager::rotatef(-side->toYRot(), 0.0f, 1.0f, 0.0f);
        GlStateManager::rotatef(90.0f, 1.0f, 0.0f, 0.0f);
        GlStateManager::translatef(-0.3125f, -0.3125f, 0.0f);
        GlStateManager::scalef(0.375f, 0.375f, 0.375f);
        Minecraft::GetInstance()->getItemRenderer()->renderStatic(item, boost::shared_ptr<LivingEntity>(),
                                                                   ItemTransforms::FIXED, 1.0f, false, NULL);
        GlStateManager::popMatrix();
    }
}
