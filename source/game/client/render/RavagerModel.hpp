#ifndef GAME_CLIENT_RENDER_RAVAGERMODEL_HPP
#define GAME_CLIENT_RENDER_RAVAGERMODEL_HPP

#include <string>

#include <boost/shared_ptr.hpp>

#include "game/client/render/Model.hpp"
#include "game/client/render/ModelDefinition.hpp"
#include "vendor/_SkinAdjustments.hpp"

class Entity;
class ModelPart;

class RavagerModel : public Model
{
public:
    RavagerModel();
    explicit RavagerModel(const ModelDefinition& modelDefinition);
    virtual ~RavagerModel();

    virtual void render(boost::shared_ptr<Entity>& entity, float limbSwing, float limbSwingAmount, float ageInTicks,
                        float netHeadYaw, float headPitch, float scale, bool useDisplayList);
    virtual void setupAnim(float limbSwing, float limbSwingAmount, float ageInTicks, float netHeadYaw, float headPitch,
                           float scale, boost::shared_ptr<Entity> entity, _SkinAdjustments skinAdjustments);
    virtual std::wstring getName() { return L"ravager"; }

    ModelPart* mHead;
    ModelPart* mBody;
    ModelPart* mMouth;
    ModelPart* mNeck;
    ModelPart* mHorns;
    ModelPart* mLeg0;
    ModelPart* mLeg1;
    ModelPart* mLeg2;
    ModelPart* mLeg3;

private:
    static const int PART_COUNT = 9;

    void build(const ModelDefinition& modelDefinition);
    void resetPose();

    ModelPart* mParts[PART_COUNT];
    float mDefaultPose[PART_COUNT][6];
};

#endif
