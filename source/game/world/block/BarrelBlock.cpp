#include "game/world/block/BarrelBlock.hpp"

#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/GameMode.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/Containers.hpp"
#include "game/item/LockableContainer.hpp"
#include "game/ui/AbstractContainerMenu.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BarrelBlockEntity.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/DirectionalBlock.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

DirectionProperty* BarrelBlock::FACING = NULL;
AbstractProperty<bool>* BarrelBlock::OPEN = static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"open"));

static const int FACE_ICONS[6][6] = {
    {1, 0, 3, 2, 5, 4}, {0, 1, 3, 2, 5, 4}, {3, 2, 1, 0, 5, 4},
    {2, 3, 0, 1, 5, 4}, {5, 4, 3, 2, 1, 0}, {4, 5, 3, 2, 0, 1},
};

static const int FACE_ROTATIONS[6][6] = {
    {0, 0, 3, 3, 3, 3}, {0, 0, 0, 0, 0, 0}, {3, 0, 0, 0, 2, 2},
    {0, 3, 0, 0, 1, 1}, {2, 2, 2, 2, 0, 0}, {1, 1, 1, 1, 0, 0},
};

BarrelBlock::BarrelBlock() : BaseEntityBlock(Material::WOOD)
{
    for (int i = 0; i < 6; i++)
        mFaceIcons[i] = NULL;
    FACING = DirectionalBlock::FACING;
    Block::DerivedInit();
    registerDefaultState(mStateDefinition->any()->setValue<bool>(OPEN, false)->setValue(FACING, Direction::DOWN));
}

unsigned int BarrelBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((tooltipData.m_bUseBlock || tooltipData.m_bUseItemOnBlock) && tooltipData.m_bCanPlace)
        return IDS_TOOLTIPS_OPEN;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* BarrelBlock::getBlockState(int data)
{
    return defaultBlockState()
        ->setValue<bool>(OPEN, ((data >> 3) & 1) != 0)
        ->setValue(FACING, Direction::from3DDataValue(data & 7));
}

int BarrelBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    return (state->getValue(FACING)->get3DDataValue() & 7) + (state->getValue(OPEN) ? 8 : 0);
}

EBlockRenderShape BarrelBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_BARREL;
}

void BarrelBlock::onRemove(Level* level, const BlockPos& pos, const BlockState* state)
{
    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (blockEntity != NULL && eTYPE_DERIVED_FROM(BlockEntityType::CONTAINER, blockEntity->GetType()))
    {
        Containers::dropContents(level, pos, boost::dynamic_pointer_cast<Container>(blockEntity));
        level->updateNeighbourForOutputSignal(pos, this);
    }
    BaseEntityBlock::onRemove(level, pos, state);
}

bool BarrelBlock::use(Level* level, const BlockPos& pos, const BlockState*, boost::shared_ptr<Player> player,
                      InteractionHand::EInteractionHand, const Direction*, float, float, float, bool clientSide)
{
    if (!clientSide && !level->mIsClientSide)
    {
        boost::shared_ptr<LockableContainer> container =
            boost::dynamic_pointer_cast<LockableContainer>(level->getBlockEntity(pos));
        if (container != NULL)
        {
            GameMode* gameMode = player->GetGameMode();
            if (gameMode != NULL)
                gameMode->RecordContainer(container->getTypeId(false), pos.x, pos.y, pos.z);
            player->openContainer(container);
        }
    }
    return true;
}

const BlockState* BarrelBlock::getStateForPlacement(Level*, const BlockPos& pos, const Direction*, float, float, float,
                                                    int auxValue, boost::shared_ptr<LivingEntity> placer)
{
    return getBlockState(auxValue)
        ->setValue<bool>(OPEN, false)
        ->setValue(FACING, Direction::getDirectionFromLivingEntity(pos, placer));
}

EPistonPushReaction BarrelBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

bool BarrelBlock::hasAnalogOutputSignal(const BlockState*)
{
    return true;
}

int BarrelBlock::getAnalogOutputSignal(const BlockState*, Level* level, const BlockPos& pos)
{
    return AbstractContainerMenu::getRedstoneSignalFromBlockEntity(level->getBlockEntity(pos));
}

void BarrelBlock::registerIcons(IconRegister* iconRegister)
{
    static const wchar_t* const FACE_ICON_NAMES[6] = {L"barrel_bottom", L"barrel_top",  L"barrel_side",
                                                      L"barrel_side",   L"barrel_side", L"barrel_side"};
    for (int i = 0; i < 6; i++)
        mFaceIcons[i] = iconRegister->registerIcon(FACE_ICON_NAMES[i]);
    mIcon = iconRegister->registerIcon(getIconName());
}

TextureAtlasSprite* BarrelBlock::getTexture(const Direction* direction, const BlockState* state)
{
    int facing = state->getValue(FACING)->get3DDataValue();
    if (state->getValue(OPEN) && facing == direction->get3DDataValue())
        return mIcon;
    return mFaceIcons[FACE_ICONS[facing][direction->get3DDataValue()]];
}

BlockStateDefinition* BarrelBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING, OPEN};
    return new BlockStateDefinition(this, properties, 2);
}

boost::shared_ptr<BlockEntity> BarrelBlock::newBlockEntity(Level* level, int)
{
    boost::shared_ptr<BlockEntity> blockEntity = boost::shared_ptr<BarrelBlockEntity>(new BarrelBlockEntity());
    blockEntity->setLevel(level);
    return blockEntity;
}

int BarrelBlock::getFaceRotation(int face, const BlockState* state)
{
    int facing = state->getValue(FACING)->get3DDataValue();
    return FACE_ROTATIONS[facing][face <= 5 ? face : 3];
}
