#include "game/client/render/PillagerModel.hpp"

#include <math.h>

#include "game/client/render/ModelPart.hpp"
#include "game/client/render/ModelPartSkin.hpp"
#include "game/client/render/TexturePack.hpp"
#include "game/client/render/TexturePackRepository.hpp"
#include "game/core/InteractionHand.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Mth.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/CrossbowItem.hpp"
#include "game/item/ItemInstance.hpp"

static float lerp(float amount, float from, float to)
{
    return to * amount + (1.0f - amount) * from;
}

PillagerModel::PillagerModel()
{
    build(*Minecraft::GetInstance()->mTexturePackRepository->defaultTexturePack->GetCustomModel(L"pillager"));
}

PillagerModel::PillagerModel(const ModelDefinition& modelDefinition)
{
    build(modelDefinition);
}

void PillagerModel::build(const ModelDefinition& modelDefinition)
{
    mTexWidth = modelDefinition.getTextureWidth();
    mTexHeight = modelDefinition.getTextureHeight();
    mWaist = new ModelPartSkin(this, L"waist", modelDefinition, NULL, 0.0f, NULL);
    mBody = new ModelPartSkin(this, L"body", modelDefinition, mWaist, 0.0f, NULL);
    mHead = new ModelPartSkin(this, L"head", modelDefinition, mBody, 0.0f, NULL);
    mNose = new ModelPartSkin(this, L"nose", modelDefinition, mHead, 0.0f, NULL);
    mLeftLeg = new ModelPartSkin(this, L"leftLeg", modelDefinition, mBody, 0.0f, NULL);
    mRightLeg = new ModelPartSkin(this, L"rightLeg", modelDefinition, mBody, 0.0f, NULL);
    mRightArm = new ModelPartSkin(this, L"rightarm", modelDefinition, mBody, 0.0f, NULL);
    mRightItem = new ModelPartSkin(this, L"rightItem", modelDefinition, mRightArm, 0.0f, NULL);
    mLeftArm = new ModelPartSkin(this, L"leftarm", modelDefinition, mBody, 0.0f, NULL);
    compileSkinnedDrawlist();
}

PillagerModel::~PillagerModel()
{
    delete mWaist;
}

void PillagerModel::render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                           float netHeadYaw, float headPitch, float scale, bool useDisplayList)
{
    setupAnim(limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale, entity, _SkinAdjustments());
    mWaist->render(scale, useDisplayList, false);
    callSkinnedDrawlist();
}

void PillagerModel::setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw,
                              float headPitch, float scale, boost::shared_ptr<Entity> entity,
                              _SkinAdjustments skinAdjustments)
{
    float swing = limbSwing * 0.6662f;
    float swingOpposite = swing + 3.1415927f;

    mHead->mXRot = headPitch * Mth::DEG_TO_RAD;
    mHead->mYRot = netHeadYaw * Mth::DEG_TO_RAD;
    mRightArm->mXRot = cosf(swingOpposite) * limbSwingAmount;
    mRightArm->mYRot = 0.0f;
    mLeftArm->mXRot = cosf(swing) * limbSwingAmount;
    mLeftArm->mYRot = 0.0f;

    if (entity != NULL)
    {
        boost::shared_ptr<LivingEntity> mob = boost::static_pointer_cast<LivingEntity>(entity);
        bool charged = CrossbowItem::isCharged(mob->getItemInHand(InteractionHand::eInteractionHand_MainHand));
        float charge = static_cast<float>(mob->getChargeAmount()) / 127.0f;
        if (charge > 0.0f && !charged)
        {
            mRightArm->mXRot = -0.9707963f;
            mRightArm->mYRot = -0.8f;
            mLeftArm->mXRot = lerp(charge, -0.9707963f, -1.5707964f);
            mLeftArm->mYRot = lerp(charge, 0.4f, 0.85f);
        }
        else if (charged)
        {
            mRightArm->mXRot = mHead->mXRot + -1.5707964f + 0.1f;
            mRightArm->mYRot = Mth::clamp(mHead->mYRot, -0.44f, 0.79f) + -0.3f;
            mLeftArm->mXRot = mHead->mXRot + -1.5f;
            mLeftArm->mYRot = Mth::clamp(mHead->mYRot, -0.79f, 0.44f) + 0.6f;
        }
    }

    if (!mRiding)
    {
        mRightLeg->mXRot = cosf(swing) * 1.4f * limbSwingAmount;
        mLeftLeg->mXRot = cosf(swingOpposite) * 1.4f * limbSwingAmount;
        mRightLeg->mYRot = 0.0f;
        mLeftLeg->mYRot = 0.0f;
        mRightLeg->mZRot = 0.0f;
        mLeftLeg->mZRot = 0.0f;
    }
    else
    {
        mRightLeg->mXRot = -1.4137167f;
        mRightLeg->mYRot = 0.31415927f;
        mRightLeg->mZRot = 0.07853982f;
        mLeftLeg->mXRot = -1.4137167f;
        mLeftLeg->mYRot = -0.31415927f;
        mLeftLeg->mZRot = -0.07853982f;
    }
}

void PillagerModel::translateToHand(float scale)
{
    float armY = mRightArm->mY;
    mRightArm->mY = 0.0f;
    mRightArm->translateTo(scale);
    mRightArm->mY = armY;

    mRightItem->mX += 1.0f;
    mRightItem->mY += -4.0f;
    mRightItem->mZ += 2.5f;
    mRightItem->translateTo(scale);
    mRightItem->mX += -1.0f;
    mRightItem->mY += 4.0f;
    mRightItem->mZ += -2.5f;
}
