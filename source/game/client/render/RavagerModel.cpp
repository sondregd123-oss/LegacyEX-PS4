#include "game/client/render/RavagerModel.hpp"

#include <algorithm>

#include "game/client/render/ModelPart.hpp"
#include "game/client/render/ModelPartSkin.hpp"
#include "game/client/render/TexturePack.hpp"
#include "game/client/render/TexturePackRepository.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Ravager.hpp"

RavagerModel::RavagerModel()
{
    build(*Minecraft::GetInstance()->mTexturePackRepository->defaultTexturePack->GetCustomModel(L"ravager"));
}

RavagerModel::RavagerModel(const ModelDefinition& modelDefinition)
{
    build(modelDefinition);
}

void RavagerModel::build(const ModelDefinition& modelDefinition)
{
    mTexWidth = modelDefinition.getTextureWidth();
    mTexHeight = modelDefinition.getTextureHeight();
    mBody = new ModelPartSkin(this, L"body", modelDefinition, NULL, 0.0f, NULL);
    mNeck = new ModelPartSkin(this, L"neck", modelDefinition, NULL, 0.0f, NULL);
    mHead = new ModelPartSkin(this, L"head", modelDefinition, mNeck, 0.0f, NULL);
    mMouth = new ModelPartSkin(this, L"mouth", modelDefinition, mHead, 0.0f, NULL);
    mHorns = new ModelPartSkin(this, L"horns", modelDefinition, mHead, 0.0f, NULL);
    mLeg0 = new ModelPartSkin(this, L"leg0", modelDefinition, NULL, 0.0f, NULL);
    mLeg1 = new ModelPartSkin(this, L"leg1", modelDefinition, NULL, 0.0f, NULL);
    mLeg2 = new ModelPartSkin(this, L"leg2", modelDefinition, NULL, 0.0f, NULL);
    mLeg3 = new ModelPartSkin(this, L"leg3", modelDefinition, NULL, 0.0f, NULL);
    compileSkinnedDrawlist();

    ModelPart* parts[PART_COUNT] = {mHead, mBody, mMouth, mNeck, mHorns, mLeg0, mLeg1, mLeg2, mLeg3};
    for (int i = 0; i < PART_COUNT; ++i)
    {
        mParts[i] = parts[i];
        mDefaultPose[i][0] = parts[i]->mX;
        mDefaultPose[i][1] = parts[i]->mY;
        mDefaultPose[i][2] = parts[i]->mZ;
        mDefaultPose[i][3] = parts[i]->mXRot;
        mDefaultPose[i][4] = parts[i]->mYRot;
        mDefaultPose[i][5] = parts[i]->mZRot;
    }
}

RavagerModel::~RavagerModel()
{
    delete mBody;
    delete mNeck;
    delete mLeg0;
    delete mLeg1;
    delete mLeg2;
    delete mLeg3;
}

void RavagerModel::resetPose()
{
    for (int i = 0; i < PART_COUNT; ++i)
    {
        mParts[i]->mX = mDefaultPose[i][0];
        mParts[i]->mY = mDefaultPose[i][1];
        mParts[i]->mZ = mDefaultPose[i][2];
        mParts[i]->mXRot = mDefaultPose[i][3];
        mParts[i]->mYRot = mDefaultPose[i][4];
        mParts[i]->mZRot = mDefaultPose[i][5];
    }
}

void RavagerModel::render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                          float netHeadYaw, float headPitch, float scale, bool useDisplayList)
{
    setupAnim(limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale, entity, _SkinAdjustments());
    mBody->render(scale, useDisplayList, false);
    mNeck->render(scale, useDisplayList, false);
    mLeg0->render(scale, useDisplayList, false);
    mLeg1->render(scale, useDisplayList, false);
    mLeg2->render(scale, useDisplayList, false);
    mLeg3->render(scale, useDisplayList, false);
    callSkinnedDrawlist();
}

void RavagerModel::setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw,
                             float headPitch, float scale, boost::shared_ptr<Entity> entity,
                             _SkinAdjustments skinAdjustments)
{
    resetPose();
    if (entity == NULL || entity->GetType() != EntityType::RAVAGER)
        return;
    Ravager* ravager = static_cast<Ravager*>(entity.get());

    if (!ravager->getSharedFlag(Entity::FLAG_STUNNED))
    {
        float phase = limbSwing * 38.17f * Mth::DEG_TO_RAD;
        float swing = Mth::cos(phase) * limbSwingAmount;
        mLeg0->mXRot += swing * 22.92f * Mth::DEG_TO_RAD;
        mLeg1->mXRot += swing * -22.92f * Mth::DEG_TO_RAD;
        mLeg2->mXRot += swing * -22.92f * Mth::DEG_TO_RAD;
        mLeg3->mXRot += swing * 22.92f * Mth::DEG_TO_RAD;
        mHead->mXRot = headPitch * Mth::DEG_TO_RAD;
        mHead->mYRot = netHeadYaw * Mth::DEG_TO_RAD;
        mHead->mZRot = 0.0f;
    }
    else
    {
        mNeck->mX += Mth::sin(ageInTicks * 0.2f) * 2.8f;
        mNeck->mY += 5.0f;
        mNeck->mXRot = 15.0f * Mth::DEG_TO_RAD;
        mNeck->mYRot = 0.0f;
        mNeck->mZRot = 0.0f;
    }

    if (ravager->getSharedFlag(Entity::FLAG_ROARING))
    {
        float amount = std::min(1.0f, ravager->mAnimTime / 20.0f);
        mMouth->mXRot = Mth::sin(amount * 180.0f * Mth::DEG_TO_RAD) * 40.0f * Mth::DEG_TO_RAD;
        mMouth->mYRot = 0.0f;
        mMouth->mZRot = 0.0f;
    }
    else if (ravager->getSharedFlag(Entity::FLAG_DELAYED_ATTACKING))
    {
        float amount = std::min(1.0f, ravager->mAnimTime / 7.5f);
        mMouth->mXRot = Mth::sin(amount * 180.0f * Mth::DEG_TO_RAD) * 40.0f * Mth::DEG_TO_RAD;
        mMouth->mYRot = 0.0f;
        mMouth->mZRot = 0.0f;
        float lunge = std::min(1.0f, ravager->mAnimTime / 15.0f);
        mNeck->mZ += Mth::sin(lunge * 180.0f * Mth::DEG_TO_RAD) * -10.0f;
    }
    else
    {
        ravager->mAnimTime = 0.0f;
        mMouth->mXRot = 1.8f * Mth::DEG_TO_RAD;
        mMouth->mYRot = 0.0f;
        mMouth->mZRot = 0.0f;
        ravager->mAnimLast = limbSwing;
        return;
    }

    ravager->mAnimTime += limbSwing - ravager->mAnimLast;
    ravager->mAnimLast = limbSwing;
}
