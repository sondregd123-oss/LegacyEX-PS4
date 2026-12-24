#ifndef GAME_CLIENT_RENDER_BELLRENDERER_HPP
#define GAME_CLIENT_RENDER_BELLRENDERER_HPP

#include "game/client/render/BlockEntityRenderer.hpp"

#include <boost/shared_ptr.hpp>

class BellModel;
class BlockEntity;

class BellRenderer : public BlockEntityRenderer
{
public:
    BellRenderer();

    virtual void render(boost::shared_ptr<BlockEntity> blockEntity, double x, double y, double z, float partialTicks,
                        int breakProgress, bool bTranslucent, float alpha, bool bUseDisplayList);

private:
    BellModel* mModel;
};

#endif
