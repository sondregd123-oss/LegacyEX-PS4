#include "game/client/render/ZombieVillagerRenderer.hpp"

#include <cmath>
#include <map>

#include "game/client/render/EntityRenderDispatcher.hpp"
#include "game/client/render/ModelDefinition.hpp"
#include "game/client/render/Renderer.hpp"
#include "game/client/render/TexturePack.hpp"
#include "game/client/render/TexturePackRepository.hpp"
#include "game/client/render/Textures.hpp"
#include "game/world/generation/Villager.hpp"
#include "game/client/render/VillagerZombieModel.hpp"
#include "game/core/Minecraft.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/generation/VillagerArmorLayer.hpp"
#include "game/world/generation/ZombieVillager.hpp"

static ResourceLocation ZOMBIE_VILLAGER_LOCATION(TN_MOB_ZOMBIE_VILLAGER_ZOMBIE_VILLAGER);
static ResourceLocation ZOMBIE_VILLAGER_FARMER_LOCATION(TN_MOB_ZOMBIE_VILLAGER_ZOMBIE_FARMER);
static ResourceLocation ZOMBIE_VILLAGER_LIBRARIAN_LOCATION(TN_MOB_ZOMBIE_VILLAGER_ZOMBIE_LIBRARIAN);
static ResourceLocation ZOMBIE_VILLAGER_PRIEST_LOCATION(TN_MOB_ZOMBIE_VILLAGER_ZOMBIE_PRIEST);
static ResourceLocation ZOMBIE_VILLAGER_SMITH_LOCATION(TN_MOB_ZOMBIE_VILLAGER_ZOMBIE_SMITH);
static ResourceLocation ZOMBIE_VILLAGER_BUTCHER_LOCATION(TN_MOB_ZOMBIE_VILLAGER_ZOMBIE_BUTCHER);

static HumanoidModel* createDefaultModel()
{
    if (Villager::useTradeTiers())
    {
        TexturePack* pack = Minecraft::GetInstance()->mTexturePackRepository->defaultTexturePack;
        if (pack->HasCustomModel(L"zombie.villager_v2"))
            return new VillagerZombieModel(*pack->GetCustomModel(L"zombie.villager_v2"));
    }
    return new VillagerZombieModel();
}

ZombieVillagerRenderer::ZombieVillagerRenderer(EntityRenderDispatcher* dispatcher)
    : HumanoidMobRenderer(dispatcher, createDefaultModel(), 0.5F)
{
    addLayer(new VillagerArmorLayer(this));
}

static const ResourceLocation* getLayeredLocation(ZombieVillager* zombieVillager)
{
    static std::map<int, ResourceLocation*> sLocations;
    int biome = zombieVillager->getBiomeId();
    int profession = zombieVillager->getVillagerProfession();
    int key = biome << 4 | profession << 8;
    std::map<int, ResourceLocation*>::iterator it = sLocations.find(key);
    if (it != sLocations.end())
        return it->second;

    bool hasProfession = profession < Villager::PROFESSION_UNSKILLED;
    arrayWithLength<int> layers(hasProfession ? 3 : 2, true);
    layers.data[0] = TN_MOB_ZOMBIE_VILLAGER_V2;
    layers.data[1] = TN_MOB_ZOMBIE_VILLAGER_V2_BIOME_TAIGA + biome;
    if (hasProfession)
        layers.data[2] = TN_MOB_ZOMBIE_VILLAGER_V2_ARMORER + profession;
    ResourceLocation* location = new ResourceLocation(layers);
    delete[] layers.data;
    sLocations[key] = location;
    return location;
}

const ResourceLocation* ZombieVillagerRenderer::getTextureLocation(boost::shared_ptr<Entity>& entity)
{
    boost::shared_ptr<ZombieVillager> zombieVillager = boost::static_pointer_cast<ZombieVillager>(entity);
    if (Villager::useTradeTiers())
        return getLayeredLocation(zombieVillager.get());
    switch (zombieVillager->getProfession())
    {
    case 0:
        return &ZOMBIE_VILLAGER_FARMER_LOCATION;
    case 1:
        return &ZOMBIE_VILLAGER_LIBRARIAN_LOCATION;
    case 2:
        return &ZOMBIE_VILLAGER_PRIEST_LOCATION;
    case 3:
        return &ZOMBIE_VILLAGER_SMITH_LOCATION;
    case 4:
        return &ZOMBIE_VILLAGER_BUTCHER_LOCATION;
    default:
        return &ZOMBIE_VILLAGER_LOCATION;
    }
}

void ZombieVillagerRenderer::setupRotations(boost::shared_ptr<LivingEntity>& entity, float ageInTicks,
                                            float rotationYaw, float partialTicks)
{
    boost::shared_ptr<ZombieVillager> zombieVillager = boost::static_pointer_cast<ZombieVillager>(entity);
    if (zombieVillager->isConverting())
    {
        rotationYaw += (float)(std::cos((double)zombieVillager->mTickCount * 3.25) * 3.1415927410125732 * 0.25);
    }

    LivingEntityRenderer::setupRotations(entity, ageInTicks, rotationYaw, partialTicks);
}

Model* ZombieVillagerRenderer::createModel(const ModelDefinition& definition)
{
    return new VillagerZombieModel(definition);
}

std::wstring ZombieVillagerRenderer::getModelName()
{
    if (Villager::useTradeTiers())
        return L"zombie.villager_v2";
    return HumanoidMobRenderer::getModelName();
}

void ZombieVillagerRenderer::bindTexture(const ResourceLocation* location)
{
    if (Villager::useTradeTiers() && location->getTextureCount() > 1)
        mDispatcher->mTextures->bindTextureLayers(location);
    else
        HumanoidMobRenderer::bindTexture(location);
}

void ZombieVillagerRenderer::renderModel(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                     float ageInTicks, float netHeadYaw, float headPitch, float scale)
{
    HumanoidMobRenderer::renderModel(entity, limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale);
    if (!Villager::useTradeTiers())
        return;
    boost::shared_ptr<Entity> renderEntity(entity);
    const ResourceLocation* location = getTextureLocation(renderEntity);
    int textureCount = location == NULL ? 0 : location->getTextureCount();
    for (int layer = 1; layer < textureCount; ++layer)
        gRenderer->TextureBind(layer, -1);
}
