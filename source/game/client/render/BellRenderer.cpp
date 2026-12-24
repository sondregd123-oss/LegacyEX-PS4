#include "game/client/render/BellRenderer.hpp"

#include "game/client/render/BellModel.hpp"
#include "game/client/render/BlockEntityRenderDispatcher.hpp"
#include "game/client/render/Textures.hpp"
#include "game/client/render/ModelPart.hpp"
#include "game/core/Direction.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Mth.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/block/BellBlock.hpp"
#include "game/world/block/BellBlockEntity.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/TypedBoxed.hpp"

static ResourceLocation BELL_TEXTURE(std::wstring(L"item/bell"));

BellRenderer::BellRenderer()
{
    mModel = new BellModel();
}

void BellRenderer::render(boost::shared_ptr<BlockEntity> blockEntity, double x, double y, double z,
                          float partialTicks, int, bool, float, bool)
{
    boost::shared_ptr<BellBlockEntity> bell = boost::static_pointer_cast<BellBlockEntity>(blockEntity);
    Block* block = bell->getBlock();
    if (block != Blocks::bell)
        return;
    int attachment = block->getBlockState(bell->getData())->getValue(BellBlock::ATTACHMENT);
    float height = attachment == BellBlock::ATTACHMENT_FLOOR ? 1.314f : 1.5f;

    GlStateManager::pushMatrix();
    GlStateManager::enableRescaleNormal();
    if (mDispatcher->mTextures != NULL)
        mDispatcher->mTextures->bindTexture(&BELL_TEXTURE);
    GlStateManager::translatef((float)x + 1.0f, (float)y + height, (float)z + 1.0f);

    float xRot = 0.0f;
    float zRot = 0.0f;
    if (bell->isShaking())
    {
        float time = (float)bell->getTicks() + partialTicks;
        float swing = Mth::sin(time / Mth::PI) / (time / 3.0f + 4.0f);
        const Direction* direction = bell->getClickDirection();
        if (direction == Direction::NORTH)
            xRot = -swing;
        else if (direction == Direction::SOUTH)
            xRot = swing;
        else if (direction == Direction::EAST)
            zRot = -swing;
        else if (direction == Direction::WEST)
            zRot = swing;
    }
    mModel->mBody->mXRot = xRot;
    mModel->mBody->mZRot = zRot;
    mModel->mBody->render(0.0625f, true, false);

    GlStateManager::color4f(1.0f, 1.0f, 1.0f, 1.0f);
    GlStateManager::popMatrix();
}
