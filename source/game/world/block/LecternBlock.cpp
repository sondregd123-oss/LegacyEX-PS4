#include "game/world/block/LecternBlock.hpp"

#include "game/client/audio/SoundEvents.hpp"
#include "game/client/audio/SoundSource.hpp"
#include "game/core/Abilities.hpp"
#include "game/core/Direction.hpp"
#include "game/core/EntityType.hpp"
#include "game/core/IconRegister.hpp"
#include "game/core/Mirror.hpp"
#include "game/core/Mth.hpp"
#include "game/core/Rotation.hpp"
#include "game/core/StringIds.hpp"
#include "game/entity/mob/ItemEntity.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/ui/BlockTooltipDataHolder.hpp"
#include "game/util/AABB.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/BlockStateDefinition.hpp"
#include "game/world/block/BooleanProperty.hpp"
#include "game/world/block/DirectionProperty.hpp"
#include "game/world/block/HorizontalDirectionalBlock.hpp"
#include "game/world/block/LecternBlockEntity.hpp"
#include "game/world/block/Material.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

DirectionProperty* LecternBlock::FACING = NULL;
AbstractProperty<bool>* LecternBlock::POWERED =
    static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"powered"));
AbstractProperty<bool>* LecternBlock::HAS_BOOK =
    static_cast<AbstractProperty<bool>*>(BooleanProperty::create(L"has_book"));

static const AABB* SHAPE = AABB::newPermanent(0.0, 0.0, 0.0, 1.0, 0.9, 1.0);

LecternBlock::LecternBlock() : BaseEntityBlock(Material::WOOD)
{
    FACING = HorizontalDirectionalBlock::FACING;
    Block::DerivedInit();
    setTicking(true);
    registerDefaultState(mStateDefinition->any()
                             ->setValue(FACING, Direction::NORTH)
                             ->setValue<bool>(POWERED, false)
                             ->setValue<bool>(HAS_BOOK, false));
    mSidesIcon = NULL;
    mBaseIcon = NULL;
    mFrontIcon = NULL;
    mSidesIcon2 = NULL;
    mTopIcon = NULL;
}

bool LecternBlock::tryPlaceBook(Level* level, const BlockPos& pos, const BlockState* state,
                                not_null_ptr<ItemInstance> item)
{
    if (state->getValue(HAS_BOOK))
        return false;
    if (!level->mIsClientSide)
        placeBook(level, pos, state, item);
    return true;
}

bool LecternBlock::hasBook(const BlockState* state)
{
    return state->getValue(HAS_BOOK);
}

void LecternBlock::placeBook(Level* level, const BlockPos& pos, const BlockState* state,
                             not_null_ptr<ItemInstance> item)
{
    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (blockEntity == NULL || blockEntity->GetType() != BlockEntityType::LECTERN)
        return;
    boost::shared_ptr<LecternBlockEntity> lectern = boost::dynamic_pointer_cast<LecternBlockEntity>(blockEntity);
    lectern->setBook(item->split(1), boost::shared_ptr<Player>());
    level->setBlock(pos, state->setValue<bool>(POWERED, false)->setValue<bool>(HAS_BOOK, true), 3, false);
    level->updateNeighborsAt(pos.below(), state->getBlock(), false);
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::ITEM_BOOK_PUT, SoundSource::eSoundSource_Blocks,
                     1.0f, 1.0f, 16.0f);
}

bool LecternBlock::takeBookFrom(Level* level, const BlockPos& pos, const BlockState* state)
{
    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (blockEntity == NULL || blockEntity->GetType() != BlockEntityType::LECTERN)
        return false;
    boost::shared_ptr<LecternBlockEntity> lectern = boost::dynamic_pointer_cast<LecternBlockEntity>(blockEntity);
    Item* book = lectern->getBook()->getItem();
    if (book != Items::writableBook && book != Items::writtenBook)
        return false;
    if (!level->mIsClientSide)
        popBook(state, level, pos);
    level->playSound(boost::shared_ptr<Player>(), pos, SoundEvents::ITEM_BOOK_PUT, SoundSource::eSoundSource_Blocks,
                     1.0f, 1.0f, 16.0f);
    return true;
}

void LecternBlock::popBook(const BlockState* state, Level* level, const BlockPos& pos)
{
    boost::shared_ptr<LecternBlockEntity> lectern =
        boost::dynamic_pointer_cast<LecternBlockEntity>(level->getBlockEntity(pos));
    const Direction* direction = state->getValue(FACING);
    not_null_ptr<ItemInstance> book = lectern->getBook()->copy();
    float offsetX = (float)direction->getStepX() * 0.25f;
    float offsetZ = (float)direction->getStepZ() * 0.25f;
    boost::shared_ptr<ItemEntity> itemEntity(
        new ItemEntity(level, (double)((float)pos.x + 0.5f + offsetX), (double)((float)pos.y + 1.0f),
                       (double)((float)pos.z + 0.5f + offsetZ), book));
    itemEntity->setDefaultPickUpDelay();
    level->addEntity(itemEntity);
    lectern->clearContent();
    level->setBlock(pos, state->setValue<bool>(POWERED, false)->setValue<bool>(HAS_BOOK, false), 3, false);
    level->updateNeighborsAt(pos.below(), state->getBlock(), false);
}

bool LecternBlock::canProvideSupport(const BlockState*, const Direction*, EBlockSupportType)
{
    return false;
}

unsigned int LecternBlock::GetInteractTooltip(const BlockTooltipDataHolder& tooltipData)
{
    if ((tooltipData.m_bUseBlock || tooltipData.m_bUseItemOnBlock) && tooltipData.m_bCanPlace)
        return tooltipData.m_pBlockState->getValue(HAS_BOOK) ? IDS_TOOLTIPS_READ : IDS_TOOLTIPS_USE;
    return Block::GetInteractTooltip(tooltipData);
}

const BlockState* LecternBlock::getBlockState(int data)
{
    return defaultBlockState()
        ->setValue(FACING, Direction::from2DDataValue(data))
        ->setValue<bool>(POWERED, ((data >> 2) & 1) != 0)
        ->setValue<bool>(HAS_BOOK, ((data >> 3) & 1) != 0);
}

int LecternBlock::convertBlockStateToLegacyData(const BlockState* state)
{
    int data = state->getValue(FACING)->get2DDataValue();
    if (state->getValue(HAS_BOOK))
        data |= 8;
    if (state->getValue(POWERED))
        data |= 4;
    return data;
}

const BlockState* LecternBlock::rotate(const BlockState* state, Rotation* rotation)
{
    return state->setValue(FACING, rotation->rotate(state->getTypedBoxed(FACING)->getValue()));
}

const BlockState* LecternBlock::mirror(const BlockState* state, Mirror* mirror)
{
    return rotate(state, mirror->getRotation(state->getValue(FACING)));
}

bool LecternBlock::isCubeShaped(const BlockState*)
{
    return false;
}

EBlockRenderShape LecternBlock::getRenderShape(const BlockState*)
{
    return BLOCK_RENDER_LECTERN;
}

const AABB* LecternBlock::getShape(const BlockState*, LevelSource*, const BlockPos&)
{
    return SHAPE;
}

EBlockFaceShape LecternBlock::getBlockFaceShape(LevelSource*, const BlockState*, const BlockPos&, const Direction*)
{
    return BLOCK_FACE_UNDEFINED;
}

bool LecternBlock::isSolidRender(const BlockState*) const
{
    return false;
}

void LecternBlock::tick(Level* level, const BlockPos& pos, const BlockState* state, Random*)
{
    if (level->mIsClientSide)
        return;
    level->setBlock(pos, state->setValue<bool>(POWERED, false), 3, false);
    level->updateNeighborsAt(pos.below(), state->getBlock(), false);
}

void LecternBlock::onRemove(Level* level, const BlockPos& pos, const BlockState* state)
{
    if (state->getValue(POWERED))
        level->updateNeighborsAt(pos.below(), this, false);
    BaseEntityBlock::onRemove(level, pos, state);
}

int LecternBlock::getSpawnResourcesAuxValue(const BlockState*)
{
    return 2;
}

bool LecternBlock::use(Level* level, const BlockPos& pos, const BlockState* state, boost::shared_ptr<Player> player,
                       InteractionHand::EInteractionHand hand, const Direction*, float, float, float, bool)
{
    if (!state->getValue(HAS_BOOK))
        return false;
    if (level->mIsClientSide)
        return true;
    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (blockEntity != NULL && blockEntity->GetType() == BlockEntityType::LECTERN)
    {
        boost::shared_ptr<LecternBlockEntity> lectern = boost::dynamic_pointer_cast<LecternBlockEntity>(blockEntity);
        player->openItemInstanceGui(lectern->getBook(), hand, lectern);
    }
    return true;
}

const BlockState* LecternBlock::getStateForPlacement(Level*, const BlockPos&, const Direction* direction, float, float,
                                                     float, int, boost::shared_ptr<LivingEntity>)
{
    return defaultBlockState()->setValue(FACING, direction->getOpposite());
}

void LecternBlock::attack(Level* level, const BlockPos& pos, boost::shared_ptr<Player> player)
{
    takeBookFrom(level, pos, level->getBlockState(pos));
    BaseEntityBlock::attack(level, pos, player);
}

int LecternBlock::getSignal(const BlockState* state, LevelSource*, const BlockPos&, const Direction*)
{
    return state->getValue(POWERED) ? 15 : 0;
}

bool LecternBlock::isSignalSource(const BlockState*)
{
    return true;
}

int LecternBlock::getDirectSignal(const BlockState* state, LevelSource*, const BlockPos&, const Direction* direction)
{
    if (direction != Direction::UP)
        return 0;
    return state->getValue(POWERED) ? 15 : 0;
}

void LecternBlock::setPlacedBy(Level* level, const BlockPos& pos, const BlockState* state,
                               boost::shared_ptr<LivingEntity> placer, not_null_ptr<ItemInstance>)
{
    level->setBlock(pos, state->setValue(FACING, placer->getDirection()->getOpposite()), 2, false);
}

EPistonPushReaction LecternBlock::getPistonPushReaction(const BlockState*)
{
    return PISTON_PUSH_NORMAL;
}

bool LecternBlock::playerWillDestroy(Level* level, const BlockPos& pos, const BlockState* state,
                                     boost::shared_ptr<Player> player)
{
    if (takeBookFrom(level, pos, state) && player->mAbilities.mInstabuild)
        return true;
    return BaseEntityBlock::playerWillDestroy(level, pos, state, player);
}

bool LecternBlock::hasAnalogOutputSignal(const BlockState*)
{
    return true;
}

int LecternBlock::getAnalogOutputSignal(const BlockState* state, Level* level, const BlockPos& pos)
{
    if (!state->getValue(HAS_BOOK))
        return 0;
    boost::shared_ptr<BlockEntity> blockEntity = level->getBlockEntity(pos);
    if (blockEntity == NULL || blockEntity->GetType() != BlockEntityType::LECTERN)
        return 0;
    boost::shared_ptr<LecternBlockEntity> lectern = boost::dynamic_pointer_cast<LecternBlockEntity>(blockEntity);
    return lectern->getRedstoneSignal();
}

void LecternBlock::registerIcons(IconRegister* iconRegister)
{
    mSidesIcon = iconRegister->registerIcon(L"lectern_sides");
    mBaseIcon = iconRegister->registerIcon(L"lectern_base");
    mFrontIcon = iconRegister->registerIcon(L"lectern_front");
    mSidesIcon2 = iconRegister->registerIcon(L"lectern_sides");
    mTopIcon = iconRegister->registerIcon(L"lectern_top");
}

TextureAtlasSprite* LecternBlock::getTexture(const Direction* direction, const BlockState*)
{
    if (direction == Direction::UP)
        return mTopIcon;
    if (direction == Direction::DOWN)
        return mSidesIcon;
    if (direction == Direction::EAST)
        return mBaseIcon;
    if (direction == Direction::WEST)
        return mSidesIcon2;
    if (direction == Direction::NORTH)
        return mFrontIcon;
    if (direction == Direction::SOUTH)
        return mSidesIcon2;
    return mIcon;
}

BlockStateDefinition* LecternBlock::createBlockStateDefinition()
{
    static const Property* properties[] = {FACING, POWERED, HAS_BOOK};
    return new BlockStateDefinition(this, properties, 3);
}

boost::shared_ptr<BlockEntity> LecternBlock::newBlockEntity(Level* level, int)
{
    boost::shared_ptr<BlockEntity> blockEntity = boost::shared_ptr<LecternBlockEntity>(new LecternBlockEntity());
    blockEntity->setLevel(level);
    return blockEntity;
}
