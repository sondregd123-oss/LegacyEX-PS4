#ifndef GAME_CLIENT_RENDER_PANDARENDERER_HPP
#define GAME_CLIENT_RENDER_PANDARENDERER_HPP

#include <boost/shared_ptr.hpp>

#include "game/client/render/MobRenderer.hpp"
#include "game/client/render/RenderLayer.hpp"

class Entity;
class EntityRenderDispatcher;
class LivingEntity;
class Model;
class ModelDefinition;
class ResourceLocation;

class PandaHoldsItemLayer : public RenderLayer
{
public:
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                        float partialTicks, float ageInTicks, float netHeadYaw, float headPitch, float scale,
                        bool bUseDisplayList);
    virtual bool colorsOnDamage();
};

class PandaRenderer : public MobRenderer
{
public:
    PandaRenderer(EntityRenderDispatcher* dispatcher);

    virtual const ResourceLocation* getTextureLocation(boost::shared_ptr<Entity>& entity);
    virtual void setupRotations(boost::shared_ptr<LivingEntity>& entity, float ageInTicks, float rotationYaw,
                                float partialTicks);
    virtual Model* createModel(const ModelDefinition& definition);
};

#endif
