#ifndef GAME_CLIENT_RENDER_CAMPFIRERENDERER_HPP
#define GAME_CLIENT_RENDER_CAMPFIRERENDERER_HPP

#include "game/client/render/BlockEntityRenderer.hpp"

#include <boost/shared_ptr.hpp>

class BlockEntity;

class CampfireRenderer : public BlockEntityRenderer
{
public:
    virtual void render(boost::shared_ptr<BlockEntity> blockEntity, double x, double y, double z, float partialTicks,
                        int breakProgress, bool bTranslucent, float alpha, bool bUseDisplayList);
};

#endif
