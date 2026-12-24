#ifndef GAME_CLIENT_RENDER_PILLAGERMODEL_HPP
#define GAME_CLIENT_RENDER_PILLAGERMODEL_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/client/render/Model.hpp"
#include "game/client/render/ModelDefinition.hpp"
#include "vendor/_SkinAdjustments.hpp"

class Entity;
class ModelPart;

class PillagerModel : public Model
{
public:
    PillagerModel();
    explicit PillagerModel(const ModelDefinition& modelDefinition);
    virtual ~PillagerModel();

    virtual void render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                        float netHeadYaw, float headPitch, float scale, bool useDisplayList);
    virtual void setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw, float headPitch,
                           float scale, boost::shared_ptr<Entity> entity, _SkinAdjustments skinAdjustments);
    virtual std::wstring getName() { return L"pillager"; }

    void translateToHand(float scale);

    ModelPart* mWaist;
    ModelPart* mBody;
    ModelPart* mHead;
    ModelPart* mNose;
    ModelPart* mRightArm;
    ModelPart* mLeftArm;
    ModelPart* mRightLeg;
    ModelPart* mLeftLeg;
    ModelPart* mRightItem;

private:
    void build(const ModelDefinition& modelDefinition);
};

#endif
