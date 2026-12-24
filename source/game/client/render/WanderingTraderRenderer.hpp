#ifndef GAME_CLIENT_RENDER_WANDERINGTRADERRENDERER_HPP
#define GAME_CLIENT_RENDER_WANDERINGTRADERRENDERER_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/client/render/MobRenderer.hpp"
#include "game/client/render/RenderLayer.hpp"

class Entity;
class EntityRenderDispatcher;
class LivingEntity;
class Model;
class ModelDefinition;
class ResourceLocation;

class VillagerItemInHandLayer : public RenderLayer
{
public:
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                        float partialTicks, float ageInTicks, float netHeadYaw, float headPitch, float scale,
                        bool bUseDisplayList);
    virtual bool colorsOnDamage();
};

class WanderingTraderRenderer : public MobRenderer
{
public:
    WanderingTraderRenderer(EntityRenderDispatcher* dispatcher);

    virtual void render(boost::shared_ptr<Entity>& entity, double x, double y, double z, float yaw, float partialTick);
    virtual const ResourceLocation* getTextureLocation(boost::shared_ptr<Entity>& entity);
    virtual std::wstring getModelName();
    virtual Model* createModel(const ModelDefinition& definition);
};

#endif
