#include "game/client/render/LecternRenderer.hpp"

#include "game/client/render/BookModel.hpp"
#include "game/core/Direction.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockEntity.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/LecternBlock.hpp"
#include "game/world/block/TypedBoxed.hpp"

static ResourceLocation BOOK_TEXTURE(TN_ITEM_BOOK);

LecternRenderer::LecternRenderer()
{
    mBookModel = new BookModel();
}

LecternRenderer::~LecternRenderer()
{
    delete mBookModel;
}

void LecternRenderer::render(boost::shared_ptr<BlockEntity> blockEntity, double x, double y, double z, float, int,
                             bool, float, bool)
{
    const BlockState* state = getLevel()->getBlockState(blockEntity->getBlockPos());
    if (dynamic_cast<LecternBlock*>(state->getBlock()) == NULL || !LecternBlock::hasBook(state))
        return;

    GlStateManager::pushMatrix();
    GlStateManager::translatef((float)x + 0.5f, (float)y + 1.0f + 0.0625f, (float)z + 0.5f);
    float rotation = state->getValue(LecternBlock::FACING)->getClockWise()->toYRot();
    GlStateManager::rotatef(-rotation, 0.0f, 1.0f, 0.0f);
    GlStateManager::rotatef(67.5f, 0.0f, 0.0f, 1.0f);
    GlStateManager::translatef(0.0f, -0.125f, 0.0f);
    bindTexture(&BOOK_TEXTURE);
    GlStateManager::enableCull();
    boost::shared_ptr<Entity> entity;
    mBookModel->render(entity, 0.0f, 0.1f, 0.9f, 1.2f, 0.0f, 0.0625f, true);
    GlStateManager::popMatrix();
}
