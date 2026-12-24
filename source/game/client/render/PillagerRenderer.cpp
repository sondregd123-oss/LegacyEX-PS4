#include "game/client/render/PillagerRenderer.hpp"

#include "game/client/render/BannerLayer.hpp"
#include "game/client/render/PillagerModel.hpp"
#include "game/core/HumanoidArm.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/generation/ItemInHandLayer.hpp"

static ResourceLocation sPillagerLocation(std::wstring(L"mob/pillager"));

class PillagerItemInHandLayer : public ItemInHandLayer
{
public:
    explicit PillagerItemInHandLayer(PillagerRenderer* renderer) : ItemInHandLayer(renderer) {}

    virtual void translateToHand(const HumanoidArm*)
    {
        static_cast<PillagerModel*>(mLivingEntityRenderer->getModel())->translateToHand(0.0625f);
    }
};

PillagerRenderer::PillagerRenderer(EntityRenderDispatcher* dispatcher)
    : MobRenderer(dispatcher, new PillagerModel(), 0.5f)
{
    addLayer(new PillagerItemInHandLayer(this));
    addLayer(new BannerLayer());
}

const ResourceLocation* PillagerRenderer::getTextureLocation(boost::shared_ptr<Entity>&)
{
    return &sPillagerLocation;
}

Model* PillagerRenderer::createModel(const ModelDefinition& definition)
{
    return new PillagerModel(definition);
}
