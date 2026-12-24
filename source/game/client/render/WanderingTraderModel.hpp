#ifndef GAME_CLIENT_RENDER_WANDERINGTRADERMODEL_HPP
#define GAME_CLIENT_RENDER_WANDERINGTRADERMODEL_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/client/render/Model.hpp"
#include "game/client/render/ModelDefinition.hpp"
#include "vendor/_SkinAdjustments.hpp"

class Entity;
class ModelPart;

class WanderingTraderModel : public Model
{
public:
    WanderingTraderModel();
    explicit WanderingTraderModel(const ModelDefinition& modelDefinition);
    virtual ~WanderingTraderModel();

    virtual void render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                        float netHeadYaw, float headPitch, float scale, bool useDisplayList);
    virtual void setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw, float headPitch,
                           float scale, boost::shared_ptr<Entity> entity, _SkinAdjustments skinAdjustments);
    virtual std::wstring getName() { return L"villager_v2"; }

    ModelPart* mHeldItem;

private:
    void build(const ModelDefinition& modelDefinition);

    ModelPart* mBody;
    ModelPart* mHead;
    ModelPart* mHelmet;
    ModelPart* mBrim;
    ModelPart* mNose;
    ModelPart* mArms;
    ModelPart* mLeg0;
    ModelPart* mLeg1;
    float mBodyPos[3];
    float mBodyWorldPos[3];
};

#endif
