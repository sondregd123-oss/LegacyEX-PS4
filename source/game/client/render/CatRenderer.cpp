#include "game/client/render/CatRenderer.hpp"

#include <string>

#include "game/client/render/CatModel.hpp"
#include "game/client/render/Model.hpp"
#include "game/client/render/ModelDefinition.hpp"
#include "game/core/Cat.hpp"
#include "game/core/DyeColor.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/biome/arrayWithLength.hpp"

static ResourceLocation sStrayTextures[Cat::TYPE_COUNT] = {
    ResourceLocation(std::wstring(L"mob/cat/white")),
    ResourceLocation(std::wstring(L"mob/cat/tuxedo")),
    ResourceLocation(std::wstring(L"mob/cat/redtabby")),
    ResourceLocation(std::wstring(L"mob/cat/siamesecat")),
    ResourceLocation(std::wstring(L"mob/cat/britishshorthair")),
    ResourceLocation(std::wstring(L"mob/cat/calico")),
    ResourceLocation(std::wstring(L"mob/cat/persian")),
    ResourceLocation(std::wstring(L"mob/cat/ragdoll")),
    ResourceLocation(std::wstring(L"mob/cat/tabby")),
    ResourceLocation(std::wstring(L"mob/cat/allblackcat")),
    ResourceLocation(std::wstring(L"mob/cat/jellie")),
};

static ResourceLocation sTameTextures[Cat::TYPE_COUNT] = {
    ResourceLocation(std::wstring(L"mob/cat/white_tame")),
    ResourceLocation(std::wstring(L"mob/cat/tuxedo_tame")),
    ResourceLocation(std::wstring(L"mob/cat/redtabby_tame")),
    ResourceLocation(std::wstring(L"mob/cat/siamesecat_tame")),
    ResourceLocation(std::wstring(L"mob/cat/britishshorthair_tame")),
    ResourceLocation(std::wstring(L"mob/cat/calico_tame")),
    ResourceLocation(std::wstring(L"mob/cat/persian_tame")),
    ResourceLocation(std::wstring(L"mob/cat/ragdoll_tame")),
    ResourceLocation(std::wstring(L"mob/cat/tabby_tame")),
    ResourceLocation(std::wstring(L"mob/cat/allblackcat_tame")),
    ResourceLocation(std::wstring(L"mob/cat/jellie_tame")),
};

static int clampCatType(int catType)
{
    if (catType < 0 || catType >= Cat::TYPE_COUNT)
        return Cat::TYPE_WHITE;
    return catType;
}

CatCollarLayer::CatCollarLayer(CatRenderer* renderer) : mRenderer(renderer)
{
}

void CatCollarLayer::render(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                            float partialTicks, float ageInTicks, float netHeadYaw, float headPitch, float scale,
                            bool bUseDisplayList)
{
    boost::shared_ptr<Cat> cat = boost::dynamic_pointer_cast<Cat>(entity);
    if (cat == NULL || !cat->isTame() || cat->isInvisible())
        return;

    mRenderer->bindTexture(CatRenderer::getTameTexture(cat->getCatType()));

    arrayWithLength<const float> colours = cat->getCollarColor()->getTextureDiffuseColors();
    GlStateManager::color3f(colours.data[0], colours.data[1], colours.data[2]);

    boost::shared_ptr<Entity> renderEntity = cat;
    mRenderer->getModel()->render(renderEntity, limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale,
                                  bUseDisplayList);
}

bool CatCollarLayer::colorsOnDamage()
{
    return true;
}

CatRenderer::CatRenderer(EntityRenderDispatcher* dispatcher) : MobRenderer(dispatcher, new CatModel(), 0.4f)
{
    addLayer(new CatCollarLayer(this));
}

const ResourceLocation* CatRenderer::getStrayTexture(int catType)
{
    return &sStrayTextures[clampCatType(catType)];
}

const ResourceLocation* CatRenderer::getTameTexture(int catType)
{
    return &sTameTextures[clampCatType(catType)];
}

const ResourceLocation* CatRenderer::getTextureLocation(boost::shared_ptr<Entity>& entity)
{
    boost::shared_ptr<Cat> cat = boost::static_pointer_cast<Cat>(entity);
    return getStrayTexture(cat->getCatType());
}

void CatRenderer::scale(boost::shared_ptr<LivingEntity>& entity, float partialTicks)
{
    LivingEntityRenderer::scale(entity, partialTicks);
    GlStateManager::scalef(0.8f, 0.8f, 0.8f);
}

void CatRenderer::setupRotations(boost::shared_ptr<LivingEntity>& entity, float ageInTicks, float rotationYaw,
                                 float partialTicks)
{
    MobRenderer::setupRotations(entity, ageInTicks, rotationYaw, partialTicks);

    boost::shared_ptr<Cat> cat = boost::static_pointer_cast<Cat>(entity);
    float lieDown = cat->getLieDownAmount(partialTicks);
    if (lieDown > 0.0f)
    {
        GlStateManager::translatef(0.4f * lieDown, 0.15f * lieDown, 0.1f * lieDown);
        GlStateManager::rotatef(90.0f * lieDown, 0.0f, 0.0f, 1.0f);
    }
}

Model* CatRenderer::createModel(const ModelDefinition& definition)
{
    return new CatModel(definition);
}
