#include "game/client/render/WanderingTraderModel.hpp"

#include "game/client/render/ModelPart.hpp"
#include "game/client/render/ModelPartSkin.hpp"
#include "game/client/render/TexturePack.hpp"
#include "game/client/render/TexturePackRepository.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Mth.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/WanderingTrader.hpp"
#include "game/world/generation/Villager.hpp"

WanderingTraderModel::WanderingTraderModel()
{
    TexturePack* pack = Minecraft::GetInstance()->mTexturePackRepository->defaultTexturePack;
    if (pack->HasCustomModel(L"villager.wandering_trader"))
        build(*pack->GetCustomModel(L"villager.wandering_trader"));
    else
        build(*pack->GetCustomModel(L"villager_v2"));
}

WanderingTraderModel::WanderingTraderModel(const ModelDefinition& modelDefinition)
{
    build(modelDefinition);
}

void WanderingTraderModel::build(const ModelDefinition& modelDefinition)
{
    mTexWidth = modelDefinition.getTextureWidth();
    mTexHeight = modelDefinition.getTextureHeight();
    mBody = new ModelPartSkin(this, L"body", modelDefinition, NULL, 0.0f, NULL);
    mHead = new ModelPartSkin(this, L"head", modelDefinition, mBody, 0.0f, NULL);
    mHelmet = new ModelPartSkin(this, L"helmet", modelDefinition, mHead, 0.0f, NULL);
    mBrim = new ModelPartSkin(this, L"brim", modelDefinition, mHead, 0.0f, NULL);
    mNose = new ModelPartSkin(this, L"nose", modelDefinition, mHead, 0.0f, NULL);
    mArms = new ModelPartSkin(this, L"arms", modelDefinition, mBody, 0.0f, NULL);
    mHeldItem = new ModelPartSkin(this, L"held_item", modelDefinition, mArms, 0.0f, NULL);
    mLeg0 = new ModelPartSkin(this, L"leg0", modelDefinition, mBody, 0.0f, NULL);
    mLeg1 = new ModelPartSkin(this, L"leg1", modelDefinition, mBody, 0.0f, NULL);
    mBodyPos[0] = mBody->mX;
    mBodyPos[1] = mBody->mY;
    mBodyPos[2] = mBody->mZ;
    mBodyWorldPos[0] = mBody->mWorldX;
    mBodyWorldPos[1] = mBody->mWorldY;
    mBodyWorldPos[2] = mBody->mWorldZ;
    compileSkinnedDrawlist();
}

WanderingTraderModel::~WanderingTraderModel()
{
    delete mBody;
}

void WanderingTraderModel::render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount,
                                  float ageInTicks, float netHeadYaw, float headPitch, float scale, bool useDisplayList)
{
    setupAnim(limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale, entity, _SkinAdjustments());
    mBody->render(scale, useDisplayList, false);
    callSkinnedDrawlist();
}

void WanderingTraderModel::setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw,
                                     float headPitch, float scale, boost::shared_ptr<Entity> entity,
                                     _SkinAdjustments skinAdjustments)
{
    float swing = limbSwing * 0.6662f;
    mArms->mXRot = -0.75f;
    mLeg0->mXRot = Mth::cos(swing) * 1.4f * limbSwingAmount * 0.5f;
    mLeg1->mXRot = Mth::cos(swing + 3.1415927f) * 1.4f * limbSwingAmount * 0.5f;
    mLeg0->mYRot = 0.0f;
    mLeg1->mYRot = 0.0f;

    if (entity == NULL)
        return;

    if (entity->GetType() == EntityType::VILLAGER)
    {
        Villager* villager = static_cast<Villager*>(entity.get());
        mArms->mXRot = villager->getInterestAnimation() * -0.15f - 0.75f;
        if (!villager->isSleeping())
        {
            mHead->mYRot = netHeadYaw * Mth::DEG_TO_RAD;
            mHead->mXRot = headPitch * Mth::DEG_TO_RAD;
            mBody->setPos(mBodyPos[0], mBodyPos[1], mBodyPos[2]);
            mBody->setWorldPos(mBodyWorldPos[0], mBodyWorldPos[1], mBodyWorldPos[2]);
            mBody->mXRot = 0.0f;
        }
        else
        {
            mBody->setPos(0.0f, 22.0f, -15.0f);
            mBody->setWorldPos(0.0f, 22.0f, -15.0f);
            mBody->mXRot = -90.0f * Mth::DEG_TO_RAD;
        }
        return;
    }

    boost::shared_ptr<WanderingTrader> trader = boost::static_pointer_cast<WanderingTrader>(entity);
    mArms->mXRot = trader->mAnimation * -0.15f - 0.75f;
}
