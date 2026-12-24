#include "game/client/render/PandaRenderer.hpp"

#include <string>

#include "game/client/render/ItemInHandRenderer.hpp"
#include "game/client/render/ModelDefinition.hpp"
#include "game/client/render/PandaModel.hpp"
#include "game/core/EquipmentSlot.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Panda.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/util/ResourceLocation.hpp"

static ResourceLocation sPandaTextures[Panda::VARIANT_COUNT] = {
    ResourceLocation(std::wstring(L"mob/panda/panda")),
    ResourceLocation(std::wstring(L"mob/panda/panda_lazy")),
    ResourceLocation(std::wstring(L"mob/panda/panda_worried")),
    ResourceLocation(std::wstring(L"mob/panda/panda_playful")),
    ResourceLocation(std::wstring(L"mob/panda/panda_brown")),
    ResourceLocation(std::wstring(L"mob/panda/panda_sneezy")),
    ResourceLocation(std::wstring(L"mob/panda/panda_aggressive")),
};

static float lerp(float amount, float from, float to)
{
    return to * amount + (1.0f - amount) * from;
}

void PandaHoldsItemLayer::render(boost::shared_ptr<LivingEntity>& entity, float, float, float, float ageInTicks,
                                 float, float, float, bool)
{
    not_null_ptr<ItemInstance> item = entity->getMainHandItem();
    if (!entity->getSharedFlag(Entity::FLAG_SITTING) || item->isEmpty() || entity->getSharedFlag(Entity::FLAG_SCARED))
        return;

    float z = -0.6f;
    if (entity->getSharedFlag(Entity::FLAG_EATING))
        z = Mth::sin(ageInTicks * 0.6f) * -0.2f + -0.6f;

    GlStateManager::pushMatrix();
    GlStateManager::translatef(0.1f, 1.4f, z);
    Minecraft::GetInstance()->getItemInHandRenderer()->renderItem(entity, item, ItemTransforms::GROUND, false, 0, true);
    GlStateManager::popMatrix();
}

bool PandaHoldsItemLayer::colorsOnDamage()
{
    return false;
}

PandaRenderer::PandaRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new PandaModel(), 1.0f)
{
    addLayer(new PandaHoldsItemLayer());
}

const ResourceLocation* PandaRenderer::getTextureLocation(boost::shared_ptr<Entity>& entity)
{
    int variant = boost::static_pointer_cast<Panda>(entity)->getVariant();
    if (variant < 0 || variant >= Panda::VARIANT_COUNT)
        variant = Panda::VARIANT_NORMAL;
    return &sPandaTextures[variant];
}

void PandaRenderer::setupRotations(boost::shared_ptr<LivingEntity>& entity, float ageInTicks, float rotationYaw,
                                   float partialTicks)
{
    MobRenderer::setupRotations(entity, ageInTicks, rotationYaw, partialTicks);
    if (entity->GetType() != EntityType::PANDA)
        return;

    Panda* panda = static_cast<Panda*>(entity.get());
    int rollCounter = panda->getRollCounter();
    if (rollCounter > 0)
    {
        const int rollLength = 32;
        float counter = static_cast<float>(rollCounter);
        float next = counter + 1.0f;
        float quarter = static_cast<float>(rollLength) * 0.25f;
        float steps = quarter - 1.0f;
        float rise = panda->isBaby() ? 0.3f : 0.8f;
        float angle;
        float height;

        if (rollCounter < rollLength / 4)
        {
            angle = 90.0f * counter / steps;
            if (quarter > next)
                angle = lerp(partialTicks, angle, 90.0f * next / steps);
            height = (rise + 0.2f) * (angle / 90.0f);
        }
        else if (rollCounter < rollLength / 2)
        {
            angle = (counter - quarter) / steps * 90.0f + 90.0f;
            if (static_cast<float>(rollLength) * 0.5f > next)
                angle = lerp(partialTicks, angle, (next - quarter) * 90.0f / steps + 90.0f);
            height = rise + 0.2f + (rise - 0.2f) * (angle - 90.0f) / 90.0f;
        }
        else if (static_cast<float>(rollLength) * 0.75f > counter)
        {
            float half = static_cast<float>(rollLength) * 0.5f;
            angle = (counter - half) / steps * 90.0f + 180.0f;
            if (static_cast<float>(rollLength) * 0.75f > next)
                angle = lerp(partialTicks, angle, (next - half) * 90.0f / steps + 180.0f);
            height = rise + rise * (270.0f - angle) / 90.0f;
        }
        else if (rollCounter < rollLength)
        {
            float threeQuarters = static_cast<float>(rollLength) * 0.75f;
            angle = (counter - threeQuarters) / steps * 90.0f + 270.0f;
            if (static_cast<float>(rollLength) > next)
                angle = lerp(partialTicks, angle, (next - threeQuarters) * 90.0f / steps + 270.0f);
            height = rise * ((360.0f - angle) / 90.0f);
        }
        else
        {
            angle = 0.0f;
            height = 0.0f;
        }

        if (rollCounter < rollLength)
        {
            GlStateManager::translatef(0.0f, height, 0.0f);
            GlStateManager::rotatef(-angle, 1.0f, 0.0f, 0.0f);
        }
    }

    float sitAmount = panda->getSitAmount(partialTicks);
    if (sitAmount > 0.0f)
    {
        GlStateManager::translatef(0.0f, 0.8f * sitAmount, 0.0f);
        GlStateManager::rotatef(lerp(sitAmount, panda->mXRot, 90.0f), 1.0f, 0.0f, 0.0f);
        GlStateManager::translatef(0.0f, -sitAmount, 0.0f);
        if (panda->getSharedFlag(Entity::FLAG_SCARED))
        {
            float shake = Mth::cos(static_cast<float>(panda->mTickCount) * 1.25f) * 3.1415927f * 0.09f;
            GlStateManager::rotatef(shake, 0.0f, 1.0f, 0.0f);
            if (panda->isBaby())
                GlStateManager::translatef(0.0f, 0.8f, 0.55f);
        }
    }

    float lieAmount = panda->getLieOnBackAmount(partialTicks);
    if (lieAmount > 0.0f)
    {
        GlStateManager::translatef(0.0f, (panda->isBaby() ? 0.5f : 1.3f) * lieAmount, 0.0f);
        GlStateManager::rotatef(lerp(lieAmount, panda->mXRot, 180.0f), 1.0f, 0.0f, 0.0f);
    }
}

Model* PandaRenderer::createModel(const ModelDefinition& definition)
{
    return new PandaModel(definition);
}
