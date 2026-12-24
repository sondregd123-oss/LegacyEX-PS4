#ifndef GAME_CLIENT_RENDER_CATRENDERER_HPP
#define GAME_CLIENT_RENDER_CATRENDERER_HPP

#include <boost/shared_ptr.hpp>

#include "game/client/render/MobRenderer.hpp"
#include "game/client/render/RenderLayer.hpp"

class Cat;
class CatRenderer;
class Entity;
class EntityRenderDispatcher;
class LivingEntity;
class Model;
class ModelDefinition;
class ResourceLocation;

class CatCollarLayer : public RenderLayer
{
public:
    CatCollarLayer(CatRenderer* renderer);

    virtual void render(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                        float partialTicks, float ageInTicks, float netHeadYaw, float headPitch, float scale,
                        bool bUseDisplayList);
    virtual bool colorsOnDamage();

private:
    CatRenderer* mRenderer;
};

class CatRenderer : public MobRenderer
{
public:
    CatRenderer(EntityRenderDispatcher* dispatcher);

    static const ResourceLocation* getStrayTexture(int catType);
    static const ResourceLocation* getTameTexture(int catType);

    virtual const ResourceLocation* getTextureLocation(boost::shared_ptr<Entity>& entity);
    virtual void scale(boost::shared_ptr<LivingEntity>& entity, float partialTicks);
    virtual void setupRotations(boost::shared_ptr<LivingEntity>& entity, float ageInTicks, float rotationYaw,
                                float partialTicks);
    virtual Model* createModel(const ModelDefinition& definition);
};

#endif
