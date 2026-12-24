#include "game/client/render/RavagerRenderer.hpp"

#include "game/client/render/RavagerModel.hpp"
#include "game/util/ResourceLocation.hpp"

static ResourceLocation sRavagerLocation(std::wstring(L"mob/illager/ravager"));

RavagerRenderer::RavagerRenderer(EntityRenderDispatcher* dispatcher)
    : MobRenderer(dispatcher, new RavagerModel(), 0.5f)
{
}

const ResourceLocation* RavagerRenderer::getTextureLocation(boost::shared_ptr<Entity>&)
{
    return &sRavagerLocation;
}

Model* RavagerRenderer::createModel(const ModelDefinition& definition)
{
    return new RavagerModel(definition);
}
