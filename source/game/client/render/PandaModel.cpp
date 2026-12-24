#include "game/client/render/PandaModel.hpp"

#include "game/client/render/ModelDefinition.hpp"
#include "game/client/render/TexturePack.hpp"
#include "game/client/render/TexturePackRepository.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Panda.hpp"
#include "game/entity/mob/LivingEntity.hpp"

static float rotlerpRad(float angle, float target, float amount)
{
    float diff = target - angle;
    while (diff < -3.1415927f)
        diff += 6.2831855f;
    while (diff >= 3.1415927f)
        diff -= 6.2831855f;
    return angle + amount * diff;
}

PandaModel::PandaModel()
    : QuadrupedModel(9, 0.0f,
                     *Minecraft::GetInstance()->mTexturePackRepository->defaultTexturePack->GetCustomModel(L"panda")),
      mSitAmount(0.0f),
      mLieOnBackAmount(0.0f),
      mRollAmount(0.0f),
      mUnhappy(false),
      mSneezing(false),
      mSneezeTime(0),
      mEating(false),
      mScared(false)
{
}

PandaModel::PandaModel(const ModelDefinition& modelDefinition)
    : QuadrupedModel(9, 0.0f, modelDefinition),
      mSitAmount(0.0f),
      mLieOnBackAmount(0.0f),
      mRollAmount(0.0f),
      mUnhappy(false),
      mSneezing(false),
      mSneezeTime(0),
      mEating(false),
      mScared(false)
{
}

void PandaModel::prepareMobModel(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                                 float partialTicks)
{
    QuadrupedModel::prepareMobModel(entity, limbSwing, limbSwingAmount, partialTicks);
    if (entity == NULL || entity->GetType() != EntityType::PANDA)
        return;

    Panda* panda = static_cast<Panda*>(entity.get());
    mSitAmount = panda->getSitAmount(partialTicks);
    mLieOnBackAmount = panda->getLieOnBackAmount(partialTicks);
    mRollAmount = panda->getRollAmount(partialTicks);
    mUnhappy = false;
    mSneezing = panda->getSharedFlag(Entity::FLAG_SNEEZING);
    mSneezeTime = panda->getSneezeCounter();
    mEating = panda->getSharedFlag(Entity::FLAG_EATING);
    mScared = panda->getSharedFlag(Entity::FLAG_SCARED);
    mYoung = panda->isBaby();
}

void PandaModel::setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw,
                           float headPitch, float scale, boost::shared_ptr<Entity> entity,
                           _SkinAdjustments skinAdjustments)
{
    QuadrupedModel::setupAnim(limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale, entity,
                              skinAdjustments);

    if (mUnhappy)
    {
        mHead->mYRot = 0.35f * Mth::sin(0.6f * ageInTicks);
        mHead->mZRot = 0.35f * Mth::sin(0.6f * ageInTicks);
        mLeg2->mXRot = -0.75f * Mth::sin(0.3f * ageInTicks);
        mLeg3->mXRot = 0.75f * Mth::sin(0.3f * ageInTicks);
    }
    else
    {
        mHead->mZRot = 0.0f;
    }

    if (mSneezing)
    {
        if (mSneezeTime < 15)
            mHead->mXRot = -0.7853982f * static_cast<float>(mSneezeTime) / 14.0f;
        else if (mSneezeTime < 20)
            mHead->mXRot = -0.7853982f + 0.7853982f * ((static_cast<float>(mSneezeTime) - 15.0f) / 5.0f);
    }

    if (mSitAmount > 0.0f)
    {
        mBody->mXRot = rotlerpRad(mBody->mXRot, 1.7407963f, mSitAmount);
        mHead->mXRot = rotlerpRad(mHead->mXRot, 1.5707964f, mSitAmount);
        mLeg2->mZRot = -0.27079642f;
        mLeg3->mZRot = 0.27079642f;
        mLeg0->mZRot = 0.5707964f;
        mLeg1->mZRot = -0.5707964f;
        if (mEating)
        {
            mHead->mXRot = 1.5707964f + 0.2f * Mth::sin(ageInTicks * 0.6f);
            mLeg2->mXRot = -0.4f - 0.2f * Mth::sin(ageInTicks * 0.6f);
            mLeg3->mXRot = -0.4f - 0.2f * Mth::sin(ageInTicks * 0.6f);
        }
        if (mScared)
        {
            mHead->mXRot = 2.1707964f;
            mLeg2->mXRot = -0.9f;
            mLeg3->mXRot = -0.9f;
        }
    }
    else
    {
        mLeg0->mZRot = 0.0f;
        mLeg1->mZRot = 0.0f;
        mLeg2->mZRot = 0.0f;
        mLeg3->mZRot = 0.0f;
    }

    if (mLieOnBackAmount > 0.0f)
    {
        mLeg0->mXRot = -0.3f * Mth::sin(ageInTicks * 0.18f);
        mLeg1->mXRot = 0.3f * Mth::sin(ageInTicks * 0.23f);
        mLeg2->mXRot = 0.3f * Mth::sin(ageInTicks * 0.15f);
        mLeg3->mXRot = -0.3f * Mth::sin(ageInTicks * 0.2f);
        mHead->mXRot = rotlerpRad(mHead->mXRot, 1.5707964f, mLieOnBackAmount);
    }

    if (mRollAmount > 0.0f)
    {
        mHead->mXRot = rotlerpRad(mHead->mXRot, 2.0561945f, mRollAmount);
        float legAge = ageInTicks * (mYoung ? 0.95f : 0.5f);
        mLeg0->mXRot = -0.5f * Mth::sin(legAge);
        mLeg1->mXRot = 0.5f * Mth::sin(legAge);
        mLeg2->mXRot = 0.5f * Mth::sin(legAge);
        mLeg3->mXRot = -0.5f * Mth::sin(legAge);
    }
}

void PandaModel::render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                        float netHeadYaw, float headPitch, float scale, bool useDisplayList)
{
    setupAnim(limbSwing, limbSwingAmount, ageInTicks, netHeadYaw, headPitch, scale, entity, _SkinAdjustments());

    if (mYoung)
    {
        GlStateManager::pushMatrix();
        GlStateManager::scalef(0.5555556f, 0.5555556f, 0.5555556f);
        GlStateManager::translatef(0.0f, 23.0f * scale, 0.3f);
        mHead->render(scale, useDisplayList, false);
        GlStateManager::popMatrix();
        GlStateManager::pushMatrix();
        GlStateManager::scalef(0.33333334f, 0.33333334f, 0.33333334f);
        GlStateManager::translatef(0.0f, 49.0f * scale, 0.0f);
    }
    else
    {
        mHead->render(scale, useDisplayList, false);
    }

    mBody->render(scale, useDisplayList, false);
    mLeg0->render(scale, useDisplayList, false);
    mLeg1->render(scale, useDisplayList, false);
    mLeg2->render(scale, useDisplayList, false);
    mLeg3->render(scale, useDisplayList, false);

    if (mYoung)
        GlStateManager::popMatrix();
    callSkinnedDrawlist();
}
