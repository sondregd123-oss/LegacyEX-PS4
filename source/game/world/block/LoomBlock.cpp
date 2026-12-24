#include "game/world/block/LoomBlock.hpp"

#include "game/client/audio/SoundType.hpp"
#include "game/core/Direction.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/Mirror.hpp"
#include "game/core/Rotation.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/network/ClientboundContainerOpenPacket.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/ui/CraftingMenu.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

LoomBlock::LoomBlock() : HorizontalDirectionalBlock(Material::WOOD)
{
    DerivedInit();
    mTopIcon = NULL;
    mFrontIcon = NULL;
    mBottomIcon = NULL;
    registerDefaultState(mStateDefinition->any()->setValue(FACING, Direction::NORTH));
}

bool LoomBlock::TestUse()
{
    return true;
}

bool LoomBlock::use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                    InteractionHand::EInteractionHand hand, const Direction* direction, float hitX, float hitY,
                    float hitZ, bool clientSide)
{
    if (clientSide)
        return false;
    if (level->mIsClientSide)
        return true;
    Loom loom(level, pos);
    player->startBlockInteraction(loom);
    return true;
}

TextureAtlasSprite* LoomBlock::getTexture(const Direction* direction, const BlockState* state)
{
    const Direction* facing = state->getValue(FACING);
    if (facing == direction)
        return mFrontIcon;
    if (facing->getOpposite() != direction)
    {
        if (direction == Direction::UP)
            return mTopIcon;
        if (direction == Direction::DOWN)
            return mBottomIcon;
    }
    return mIcon;
}

void LoomBlock::registerIcons(IconRegister* iconRegister)
{
    mIcon = iconRegister->registerIcon(L"loom_side");
    mTopIcon = iconRegister->registerIcon(L"loom_top");
    mFrontIcon = iconRegister->registerIcon(L"loom_front");
    mBottomIcon = iconRegister->registerIcon(L"loom_bottom");
}

BlockStateDefinition* LoomBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING};
    return new BlockStateDefinition(this, properties, 1);
}

const BlockState* LoomBlock::rotate(const BlockState* state, Rotation* rotation)
{
    return state->setValue(FACING, rotation->rotate(state->getValue(FACING)));
}

const BlockState* LoomBlock::mirror(const BlockState* state, Mirror* mirror)
{
    return state->rotate(mirror->getRotation(state->getValue(FACING)));
}

const BlockState* LoomBlock::getStateForPlacement(Level* level, const BlockPos& pos, const Direction* direction,
                                                  float hitX, float hitY, float hitZ, int auxValue,
                                                  boost::shared_ptr<LivingEntity> placer)
{
    return defaultBlockState()->setValue(FACING, placer->getDirection()->getOpposite());
}

int LoomBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return state->getValue(FACING)->get2DDataValue();
}

const BlockState* LoomBlock::getBlockState(int data)
{
    return defaultBlockState()->setValue(FACING, Direction::from2DDataValue(data));
}

EPistonPushReaction LoomBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

unsigned int LoomBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((tooltipData.m_bUseBlock || tooltipData.m_bUseItemOnBlock) && tooltipData.m_bCanPlace)
        return IDS_TOOLTIPS_USE;
    return Block::GetInteractTooltip(tooltipData);
}

int LoomBlock::getSpawnResourcesAuxValue(const BlockState*)
{
    return 2;
}

EBlockRenderShape LoomBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_LOOM;
}

LoomBlock::Loom::Loom(Level* level, const BlockPos& pos) : InteractionObject()
{
    mLevel = level;
    mBlockPos = pos;
}

AbstractContainerMenu* LoomBlock::Loom::createMenu(boost::shared_ptr<Inventory> inventory,
                                                   boost::shared_ptr<Player> player)
{
    return new CraftingMenu(inventory, mLevel, mBlockPos);
}

int LoomBlock::Loom::getTypeId(bool large)
{
    return ClientboundContainerOpenPacket::LOOM;
}

std::wstring LoomBlock::Loom::getName()
{
    return L"loom";
}

std::wstring LoomBlock::Loom::getCustomName()
{
    return L"";
}

bool LoomBlock::Loom::hasCustomName()
{
    return false;
}

std::wstring LoomBlock::Loom::getDisplayName()
{
    return L"";
}
