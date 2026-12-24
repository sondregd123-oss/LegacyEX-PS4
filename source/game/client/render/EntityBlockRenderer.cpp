#include "game/client/render/EntityBlockRenderer.hpp"
#include "game/core/EntityType.hpp"

#include "game/client/render/BlockEntityRenderDispatcher.hpp"
#include "game/client/render/GameRenderer.hpp"
#include "game/client/render/ItemRenderer.hpp"
#include "game/client/render/ModelPart.hpp"
#include "game/client/render/ShieldModel.hpp"
#include "game/client/render/Textures.hpp"
#include "game/core/Minecraft.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/client/render/SkullBlockRenderer.hpp"
#include "game/core/Direction.hpp"
#include "game/core/DyeColor.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/item/Item.hpp"
#include "game/item/Items.hpp"
#include "game/world/block/BannerBlockEntity.hpp"
#include "game/world/block/BedBlockEntity.hpp"
#include "game/world/block/Blocks.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif
#include "game/world/block/Block.hpp"
#include "game/world/block/ChestBlockEntity.hpp"
#include "game/world/block/ConduitBlockEntity.hpp"
#include "game/world/block/EnderChestBlockEntity.hpp"
#include "game/world/block/ShulkerBoxBlock.hpp"
#include "game/world/block/ShulkerBoxBlockEntity.hpp"
#include "game/world/block/SkullBlockEntity.hpp"

EntityBlockRenderer* EntityBlockRenderer::instance = NULL;

static ResourceLocation SHIELD_LOCATION(std::wstring(L"item/shield/shield"));

EntityBlockRenderer::EntityBlockRenderer()
{
    mChestBlockEntity = boost::shared_ptr<ChestBlockEntity>(new ChestBlockEntity());
    mTrappedChestBlockEntity = boost::shared_ptr<ChestBlockEntity>(new ChestBlockEntity(ChestBlock::TYPE_LEFT, false));
    mEnderChestBlockEntity = boost::shared_ptr<EnderChestBlockEntity>(new EnderChestBlockEntity());
    mBannerBlockEntity = boost::shared_ptr<BannerBlockEntity>(new BannerBlockEntity());
    mSkullBlockEntity = boost::shared_ptr<SkullBlockEntity>(new SkullBlockEntity());
    mShulkerBoxBlockEntity = boost::shared_ptr<ShulkerBoxBlockEntity>(new ShulkerBoxBlockEntity());
    mBedBlockEntity = boost::shared_ptr<BedBlockEntity>(new BedBlockEntity());
    mConduitBlockEntity = boost::shared_ptr<ConduitBlockEntity>(new ConduitBlockEntity());
    mShieldModel = new ShieldModel();
}

void EntityBlockRenderer::renderByItem(not_null_ptr<ItemInstance> item, float partialTicks, bool bTranslucent,
                                       bool bUseDisplayList)
{
    Item* itemType = item->getItem();

    if (item->getItem() == Items::banner)
    {
        mBannerBlockEntity->setItemValues(item, false);
        BlockEntityRenderDispatcher::instance->render(mBannerBlockEntity, 0.0, 0.0, 0.0, 0.0F, true, partialTicks,
                                                      true);
    }
    else if (Items::shield != NULL && itemType == Items::shield)
    {
        GlStateManager::pushMatrix();
        GlStateManager::scalef(1.0F, -1.0F, -1.0F);
        Minecraft::GetInstance()->mTextures->bindTexture(&SHIELD_LOCATION);
        mShieldModel->mPlateFront->render(0.0625F, true, false);
        Minecraft::GetInstance()->mTextures->bindTexture(&SHIELD_LOCATION);
        mShieldModel->render(true);
        if (itemType->isFoil(item))
            renderShieldFoil();
        GlStateManager::popMatrix();
    }
    else if (itemType == Items::bed)
    {
        mBedBlockEntity->setItemValues(item);
        BlockEntityRenderDispatcher::instance->render(mBedBlockEntity, 0.0, 0.0, 0.0, 0.0F, true, partialTicks, true);
    }
    else if (itemType == Items::skull)
    {
        if (SkullBlockRenderer::instance != NULL)
        {
            GlStateManager::pushMatrix();
            GlStateManager::disableCull();
            SkullBlockRenderer::instance->renderSkull(0.0F, 0.0F, 0.0F, Direction::UP, 180.0F, 0.0F,
                                                      item->getAuxValue(), -1, 0.0F, bUseDisplayList);
            GlStateManager::enableCull();
            GlStateManager::popMatrix();
        }
    }
    else if (itemType == Item::byBlock(Blocks::ender_chest))
    {
        BlockEntityRenderDispatcher::instance->render(mEnderChestBlockEntity, 0.0, 0.0, 0.0, 0.0F, bTranslucent,
                                                      partialTicks, bUseDisplayList);
    }
    else if (itemType == Item::byBlock(Blocks::trapped_chest))
    {
        BlockEntityRenderDispatcher::instance->render(mTrappedChestBlockEntity, 0.0, 0.0, 0.0, 0.0F, bTranslucent,
                                                      partialTicks, bUseDisplayList);
    }
    else if (itemType == Item::byBlock(Blocks::conduit))
    {
        BlockEntityRenderDispatcher::instance->render(mConduitBlockEntity, 0.0, 0.0, 0.0, 0.0F, bTranslucent,
                                                      partialTicks, bUseDisplayList);
    }
    else
    {
        if (dynamic_cast<ShulkerBoxBlock*>(Block::byItem(itemType)) != NULL)
        {
#ifdef MINECRAFT_PC
            if (Block::getId(Block::byItem(itemType)) == 229 && PcUpdate114Enabled())
                *mShulkerBoxBlockEntity = ShulkerBoxBlockEntity();
            else
                *mShulkerBoxBlockEntity = ShulkerBoxBlockEntity(
                    static_cast<ShulkerBoxBlock*>(Block::byItem(itemType))->getDyeColor());
#else
            *mShulkerBoxBlockEntity = ShulkerBoxBlockEntity(
                static_cast<ShulkerBoxBlock*>(Block::byItem(itemType))->getDyeColor());
#endif
            BlockEntityRenderDispatcher::instance->render(mShulkerBoxBlockEntity, 0.0, 0.0, 0.0, 0.0F, bTranslucent,
                                                          partialTicks, bUseDisplayList);
        }
        else
        {
            BlockEntityRenderDispatcher::instance->render(mChestBlockEntity, 0.0, 0.0, 0.0, 0.0F, bTranslucent,
                                                          partialTicks, bUseDisplayList);
        }
    }
}

void EntityBlockRenderer::renderShieldFoil()
{
    Minecraft::GetInstance()->mGameRenderer->resetFogColor(true);
    GlStateManager::depthFunc(2);
    GlStateManager::disableLighting();
    GlStateManager::enableBlend();
    GlStateManager::blendFunc(2, 1);
    Minecraft::GetInstance()->mTextures->bindTexture(&ItemRenderer::ENCHANT_GLINT_LOCATION);
    GlStateManager::matrixMode(2);
    GlStateManager::pushMatrix();
    GlStateManager::color4f(0.38F, 0.19F, 0.608F, 1.0F);
    GlStateManager::scalef(0.125F, 0.125F, 0.125F);
    float offset = (float)(Minecraft::currentTimeMillis() % 3000LL) / 3000.0F * 8.0F;
    GlStateManager::translatef(offset, 0.0F, 0.0F);
    GlStateManager::rotatef(-50.0F, 0.0F, 0.0F, 1.0F);
    mShieldModel->mPlateFront->render(0.0625F, true, false);
    mShieldModel->render(true);
    GlStateManager::popMatrix();
    GlStateManager::pushMatrix();
    GlStateManager::color4f(0.38F, 0.19F, 0.608F, 1.0F);
    GlStateManager::scalef(0.125F, 0.125F, 0.125F);
    float offset2 = (float)(Minecraft::currentTimeMillis() % 4873LL) / 4873.0F * 8.0F;
    GlStateManager::translatef(-offset2, 0.0F, 0.0F);
    GlStateManager::rotatef(10.0F, 0.0F, 0.0F, 1.0F);
    mShieldModel->mPlateFront->render(0.0625F, true, false);
    mShieldModel->render(true);
    GlStateManager::matrixMode(2);
    GlStateManager::popMatrix();
    GlStateManager::matrixMode(0);
    GlStateManager::disableBlend();
    GlStateManager::enableLighting();
    GlStateManager::depthFunc(3);
    Minecraft::GetInstance()->mGameRenderer->resetFogColor(false);
}
