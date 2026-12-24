#ifndef GAME_CLIENT_RENDER_BANNERLAYER_HPP
#define GAME_CLIENT_RENDER_BANNERLAYER_HPP

#include <boost/shared_ptr.hpp>

#include "game/client/render/RenderLayer.hpp"

class LivingEntity;

class BannerLayer : public RenderLayer
{
public:
    virtual void render(boost::shared_ptr<LivingEntity>& entity, float limbSwing, float limbSwingAmount,
                        float partialTicks, float ageInTicks, float netHeadYaw, float headPitch, float scale,
                        bool bUseDisplayList);
    virtual bool colorsOnDamage();
};

#endif
