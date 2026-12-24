#include "game/client/render/WanderingTraderRenderer.hpp"

#include "game/client/render/EntityRenderDispatcher.hpp"
#include "game/client/render/ItemInHandRenderer.hpp"
#include "game/client/render/Tesselator.hpp"
#include "game/client/render/TextureAtlasSprite.hpp"
#include "game/client/render/Textures.hpp"
#include "game/client/render/WanderingTraderModel.hpp"
#include "game/core/BufferBuilder.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Options.hpp"
#include "game/core/WanderingTrader.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/util/ResourceLocation.hpp"

static ResourceLocation sWanderingTraderLocation(std::wstring(L"mob/wandering_trader"));

void VillagerItemInHandLayer::render(boost::shared_ptr<LivingEntity>& entity, float, float, float, float, float,
                                     float, float, bool)
{
    not_null_ptr<ItemInstance> item = entity->getMainHandItem();
    if (item->isEmpty())
        return;

    GlStateManager::color4f(1.0f, 1.0f, 1.0f, 1.0f);
    GlStateManager::pushMatrix();
    GlStateManager::translatef(0.0f, 0.4f, -0.4f);
    GlStateManager::rotatef(-0.75f * Mth::RAD_TO_DEG, 1.0f, 0.0f, 0.0f);
    Minecraft::GetInstance()->getItemInHandRenderer()->renderItem(entity, item, ItemTransforms::NONE, false, 0, true);
    GlStateManager::popMatrix();
}

bool VillagerItemInHandLayer::colorsOnDamage()
{
    return false;
}

WanderingTraderRenderer::WanderingTraderRenderer(EntityRenderDispatcher* dispatcher)
    : MobRenderer(dispatcher, new WanderingTraderModel(), 0.5f)
{
    addLayer(new VillagerItemInHandLayer());
}

void WanderingTraderRenderer::render(boost::shared_ptr<Entity>& entity, double x, double y, double z, float yaw,
                                     float partialTick)
{
    MobRenderer::render(entity, x, y, z, yaw, partialTick);

    boost::shared_ptr<WanderingTrader> trader = boost::static_pointer_cast<WanderingTrader>(entity);
    if (!trader->isTrading())
        return;

    not_null_ptr<ItemInstance> emerald(new ItemInstance(Items::emerald, 1));
    TextureAtlasSprite* icon = emerald->getItem()->getIcon(emerald);
    if (icon == NULL)
        return;

    float flip = mDispatcher->mOptions->mThirdPersonView == 2 ? -1.0f : 1.0f;
    GlStateManager::pushMatrix();
    GlStateManager::translatef(static_cast<float>(x), static_cast<float>(y) + trader->mBbHeight + 0.5f,
                               static_cast<float>(z));
    GlStateManager::normal3f(0.0f, 1.0f, 0.0f);
    GlStateManager::rotatef(180.0f - mDispatcher->mCameraYRot, 0.0f, 1.0f, 0.0f);
    GlStateManager::rotatef(-(mDispatcher->mCameraXRot * flip), 1.0f, 0.0f, 0.0f);
    GlStateManager::scalef(0.5f, 0.5f, 0.5f);
    GlStateManager::enableBlend();
    GlStateManager::blendFunc(4, 5);
    bindTexture(&ITEM_LOCATION);

    Tesselator* tesselator = Tesselator::getInstance();
    BufferBuilder* builder = tesselator->getBuilder();
    float u0 = icon->getU0(false);
    float u1 = icon->getU1(false);
    float v0 = icon->getV0(false);
    float v1 = icon->getV1(false);
    builder->begin();
    builder->color(0xffffff, 0x80);
    builder->normal(0.0f, 1.0f, 0.0f);
    builder->vertexUV(-0.5f, -0.25f, 0.0f, u0, v1);
    builder->vertexUV(0.5f, -0.25f, 0.0f, u1, v1);
    builder->vertexUV(0.5f, 0.75f, 0.0f, u1, v0);
    builder->vertexUV(-0.5f, 0.75f, 0.0f, u0, v0);
    tesselator->end();

    GlStateManager::disableBlend();
    GlStateManager::popMatrix();
}

const ResourceLocation* WanderingTraderRenderer::getTextureLocation(boost::shared_ptr<Entity>&)
{
    return &sWanderingTraderLocation;
}

std::wstring WanderingTraderRenderer::getModelName()
{
    return L"villager.wandering_trader";
}

Model* WanderingTraderRenderer::createModel(const ModelDefinition& definition)
{
    return new WanderingTraderModel(definition);
}
