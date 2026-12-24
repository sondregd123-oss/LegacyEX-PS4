#include "game/world/block/SignBlock.hpp"
#include "game/core/StringIds.hpp"
#include "game/core/EntityType.hpp"

#include "game/core/IconRegister.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelSource.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/block/Block.hpp"
#include "game/world/block/BlockEntity.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/SignBlockEntity.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

static const AABB* gSignShape = AABB::newPermanent(0.25, 0.0, 0.25, 0.75, 1.0, 0.75);

SignBlock::SignBlock() : BaseEntityBlock(Material::WOOD)
{
#ifdef MINECRAFT_PC
    mWoodType = 0;
#endif
}

#ifdef MINECRAFT_PC
SignBlock::SignBlock(int woodType) : BaseEntityBlock(Material::WOOD)
{
    mWoodType = woodType;
}

static Item* getSignItem(int woodType)
{
    switch (woodType)
    {
    case 0:
        return Items::sign;
    case 1:
        return Items::spruceSign;
    case 2:
        return Items::birchSign;
    case 3:
        return Items::jungleSign;
    case 4:
        return Items::acaciaSign;
    case 5:
        return Items::darkOakSign;
    default:
        return NULL;
    }
}

bool SignBlock::isStandingSign(Block* block)
{
    return block == Blocks::standing_sign || block == Blocks::standing_sign_spruce
           || block == Blocks::standing_sign_birch || block == Blocks::standing_sign_acacia
           || block == Blocks::standing_sign_jungle || block == Blocks::standing_sign_dark_oak;
}
#endif

boost::shared_ptr<BlockEntity> SignBlock::newBlockEntity(Level* level, int)
{
    boost::shared_ptr<BlockEntity> entity = boost::shared_ptr<SignBlockEntity>(new SignBlockEntity());
    entity->setLevel(level);
    return entity;
}

const AABB* SignBlock::getShape(const BlockState*, LevelSource*, const BlockPos&)
{
    return gSignShape;
}

const AABB* SignBlock::getClipAABB(const BlockState*, LevelSource*, const BlockPos&)
{
    return NULL_AABB;
}

bool SignBlock::isCubeShaped(const BlockState*)
{
    return false;
}

bool SignBlock::hasCustomBreakingProgress(const BlockState*)
{
    return true;
}

bool SignBlock::isPathfindable(LevelSource*, const BlockPos&)
{
    return true;
}

bool SignBlock::isSolidRender(const BlockState*) const
{
    return false;
}

bool SignBlock::isPossibleToRespawnInThis()
{
    return true;
}

Item* SignBlock::getResource(const BlockState*, Random*, int)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        return getSignItem(mWoodType);
#endif
    return Items::sign;
}

not_null_ptr<ItemInstance> SignBlock::getCloneItemInstance(Level*, const BlockPos&, const BlockState*)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        return not_null_ptr<ItemInstance>(new ItemInstance(getSignItem(mWoodType)));
#endif
    return not_null_ptr<ItemInstance>(new ItemInstance(Items::sign));
}

bool SignBlock::use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                    InteractionHand::EInteractionHand, const Direction*, float, float, float, bool)
{
    if (level->mIsClientSide)
        return true;

    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (eTYPE_DERIVED_FROM(BlockEntityType::SIGN, blockEntity->GetType()))
        return boost::static_pointer_cast<SignBlockEntity>(blockEntity)->executeClickCommands(player);
    return false;
}

bool SignBlock::mayPlace(Level* level, const BlockPos& pos)
{
    return !touchesCactus(level, pos) && Block::mayPlace(level, pos);
}

EPistonPushReaction SignBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_DESTROY;
}

EBlockFaceShape SignBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&, const Direction*)
{
    return BLOCK_FACE_UNDEFINED;
}

unsigned int SignBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    unsigned int result = Block::GetInteractTooltip(tooltipData);
    if (!tooltipData.m_pPlayer->isSneaking() && (result == IDS_TOOLTIPS_PLACE || result == IDS_TOOLTIPS_HANG))
        return IDS_NONE;
    return result;
}

TextureAtlasSprite* SignBlock::getTexture(const Direction* direction, const BlockState* state)
{
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled())
        return Blocks::planks->getTexture(direction, Blocks::planks->getBlockState(mWoodType));
#endif
    return Blocks::planks->getTexture(direction);
}

void SignBlock::registerIcons(IconRegister*)
{
}

EBlockRenderShape SignBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_INVISIBLE;
}
