#ifndef GAME_CLIENT_RENDER_PANDAMODEL_HPP
#define GAME_CLIENT_RENDER_PANDAMODEL_HPP

#include <boost/shared_ptr.hpp>

#include "game/client/render/QuadrupedModel.hpp"

class Entity;
class LivingEntity;
class ModelDefinition;

class PandaModel : public QuadrupedModel
{
public:
    PandaModel();
    PandaModel(const ModelDefinition& modelDefinition);

    virtual void render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                        float netHeadYaw, float headPitch, float scale, bool useDisplayList);
    virtual void setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw, float headPitch,
                           float scale, boost::shared_ptr<Entity> entity, _SkinAdjustments skinAdjustments);
    virtual std::wstring getName() { return L"panda"; }
    virtual void prepareMobModel(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                                 float partialTicks);

private:
    float mSitAmount;
    float mLieOnBackAmount;
    float mRollAmount;
    bool mUnhappy;
    bool mSneezing;
    int mSneezeTime;
    bool mEating;
    bool mScared;
};

#endif
