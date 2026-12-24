#ifndef GAME_CLIENT_RENDER_LECTERNRENDERER_HPP
#define GAME_CLIENT_RENDER_LECTERNRENDERER_HPP

#include "game/client/render/BlockEntityRenderer.hpp"

#include <boost/shared_ptr.hpp>

class BlockEntity;
class BookModel;

class LecternRenderer : public BlockEntityRenderer
{
public:
    LecternRenderer();
    virtual ~LecternRenderer();

    virtual void render(boost::shared_ptr<BlockEntity> blockEntity, double x, double y, double z, float partialTicks,
                        int breakProgress, bool bTranslucent, float alpha, bool bUseDisplayList);

private:
    BookModel* mBookModel;
};

#endif
