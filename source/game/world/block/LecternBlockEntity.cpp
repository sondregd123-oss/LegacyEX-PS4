#include "game/world/block/LecternBlockEntity.hpp"

#include "game/core/EntityType.hpp"
#include "game/core/Mth.hpp"
#include "game/core/SharedConstants.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/data/Tag.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/item/WrittenBookItem.hpp"
#include "game/network/ClientboundBlockEntityDataPacket.hpp"
#include "game/server/ServerLevel.hpp"
#include "game/ui/LecternMenu.hpp"
#include "game/world/Dimension.hpp"
#include "game/world/DimensionType.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/LecternBlock.hpp"
#include "game/world/block/TypedBoxed.hpp"
#include "game/world/generation/Player.hpp"

static int getPageCount(not_null_ptr<ItemInstance> book)
{
    CompoundTag* tag = book->getTag();
    if (tag == NULL)
        return 0;
    return tag->getList(WrittenBookItem::TAG_PAGES, Tag::TAG_STRING)->size();
}

LecternBlockEntity::LecternBlockEntity() : LockableContainerBlockEntity(), mBook(ItemInstance::EMPTY)
{
    mPage = 0;
    mPageCount = 0;
    mName = boost::shared_ptr<CensoredString>(new CensoredString());
}

LecternBlockEntity::~LecternBlockEntity()
{
}

BlockEntity* LecternBlockEntity::create()
{
    return new LecternBlockEntity();
}

uint64_t LecternBlockEntity::GetType()
{
    return BlockEntityType::LECTERN;
}

not_null_ptr<ItemInstance> LecternBlockEntity::getBook()
{
    return mBook;
}

void LecternBlockEntity::setBook(not_null_ptr<ItemInstance> book, boost::shared_ptr<Player> player)
{
    mBook = resolveBook(book, player);
    mPage = 0;
    mPageCount = getPageCount(mBook);
    setChanged();
}

int LecternBlockEntity::getPage()
{
    return mPage;
}

void LecternBlockEntity::setPage(int page)
{
    int clamped = Mth::clamp(page, 0, mPageCount - 1);
    if (clamped == mPage)
        return;
    mPage = clamped;
    setChanged();
    const BlockState* state = mLevel->getBlockState(getBlockPos());
    mLevel->setBlock(getBlockPos(), state->setValue<bool>(LecternBlock::POWERED, true), 3, false);
    mLevel->updateNeighborsAt(getBlockPos().below(), state->getBlock(), false);
    mLevel->addToTickNextTick(getBlockPos(), state->getBlock(), 2);
}

int LecternBlockEntity::getRedstoneSignal()
{
    float progress = mPageCount > 1 ? (float)mPage / ((float)mPageCount - 1.0f) : 1.0f;
    int signal = Mth::floor(progress * 14.0f);
    Item* book = mBook->getItem();
    return signal + ((book == Items::writableBook || book == Items::writtenBook) ? 1 : 0);
}

not_null_ptr<ItemInstance> LecternBlockEntity::resolveBook(not_null_ptr<ItemInstance> book,
                                                           boost::shared_ptr<Player> player)
{
    if (dynamic_cast<ServerLevel*>(mLevel) != NULL && player != NULL && book->getItem() == Items::writtenBook)
        static_cast<WrittenBookItem*>(book->getItem())->resolveBookComponents(book, player);
    return book;
}

void LecternBlockEntity::onBookItemRemove()
{
    mPage = 0;
    mPageCount = 0;
    const BlockState* state = mLevel->getBlockState(getBlockPos());
    mLevel->setBlock(getBlockPos(),
                     state->setValue<bool>(LecternBlock::POWERED, false)->setValue<bool>(LecternBlock::HAS_BOOK, false),
                     3, false);
    mLevel->updateNeighborsAt(getBlockPos().below(), state->getBlock(), false);
}

unsigned int LecternBlockEntity::getContainerSize()
{
    return 1;
}

bool LecternBlockEntity::isEmpty()
{
    return mBook->isEmpty();
}

not_null_ptr<ItemInstance> LecternBlockEntity::getItem(unsigned int slot)
{
    if (slot != 0)
        return ItemInstance::EMPTY;
    return mBook;
}

not_null_ptr<ItemInstance> LecternBlockEntity::removeItem(unsigned int slot, int count)
{
    if (slot != 0)
        return ItemInstance::EMPTY;
    not_null_ptr<ItemInstance> removed = mBook->split(count);
    if (mBook->isEmpty())
        onBookItemRemove();
    return removed;
}

not_null_ptr<ItemInstance> LecternBlockEntity::removeItemNoUpdate(int slot)
{
    if (slot != 0)
        return ItemInstance::EMPTY;
    not_null_ptr<ItemInstance> removed = mBook;
    mBook = ItemInstance::EMPTY;
    onBookItemRemove();
    return removed;
}

void LecternBlockEntity::setItem(unsigned int, not_null_ptr<ItemInstance>)
{
}

std::wstring LecternBlockEntity::getName()
{
    if (hasCustomName())
        return mName->get();
    return std::wstring(L"");
}

std::wstring LecternBlockEntity::getCustomName()
{
    if (hasCustomName())
        return mName->get();
    return std::wstring(L"");
}

bool LecternBlockEntity::hasCustomName()
{
    if (!mName->checkParentalFilter())
        return false;
    return !mName->raw().empty();
}

std::wstring LecternBlockEntity::getDisplayName()
{
    return LockableContainerBlockEntity::getDisplayName();
}

int LecternBlockEntity::getMaxStackSize()
{
    return 1;
}

void LecternBlockEntity::setChanged()
{
    BlockEntity::setChanged();
}

bool LecternBlockEntity::stillValid(boost::shared_ptr<Player> player)
{
    if (mLevel->getBlockEntity(mPos) != shared_from_this())
        return false;
    if (player->distanceAsIfHitscanned(mPos, *player->mBoundingBox) > SharedConstants::CONTAINER_INTERACT_DISTANCE_SQR)
        return false;
    Item* book = mBook->getItem();
    return book == Items::writableBook || book == Items::writtenBook;
}

void LecternBlockEntity::startOpen(boost::shared_ptr<Player>)
{
}

void LecternBlockEntity::stopOpen(boost::shared_ptr<Player>)
{
}

bool LecternBlockEntity::canPlaceItem(int, not_null_ptr<ItemInstance>)
{
    return false;
}

int LecternBlockEntity::getContainerData(int id)
{
    return id == 0 ? mPage : 0;
}

void LecternBlockEntity::setContainerData(int id, int value)
{
    if (id == 0)
        setPage(value);
}

int LecternBlockEntity::getContainerDataCount()
{
    return 1;
}

void LecternBlockEntity::clearContent()
{
    setBook(ItemInstance::EMPTY, boost::shared_ptr<Player>());
}

int LecternBlockEntity::getTypeId(bool)
{
    return 22;
}

AbstractContainerMenu* LecternBlockEntity::createMenu(boost::shared_ptr<Inventory>, boost::shared_ptr<Player>)
{
    return new LecternMenu(boost::dynamic_pointer_cast<Container>(shared_from_this()));
}

InteractionObject::NameData LecternBlockEntity::GetNetworkNameData()
{
    return InteractionObject::NameData(mName->raw(), mName->getUUID(), mName->isUUIDLocal(), mName->isChatCensored());
}

void LecternBlockEntity::load(CompoundTag* tag)
{
    BlockEntity::load(tag);
    if (tag->contains(L"Book", Tag::TAG_COMPOUND))
        mBook = resolveBook(not_null_ptr<ItemInstance>(new ItemInstance(tag->getCompound(L"Book"))),
                            boost::shared_ptr<Player>());
    else
        mBook = ItemInstance::EMPTY;
    mPageCount = getPageCount(mBook);
    mPage = Mth::clamp(tag->getInt(L"Page"), 0, mPageCount - 1);
}

CompoundTag* LecternBlockEntity::save(CompoundTag* tag)
{
    BlockEntity::save(tag);
    if (!mBook->isEmpty())
    {
        tag->putBoolean(L"hasBook", !mBook->isEmpty());
        tag->put(L"Book", mBook->save(new CompoundTag()));
        tag->putInt(L"Page", mPage);
    }
    return tag;
}

void LecternBlockEntity::tick()
{
}

boost::shared_ptr<Packet> LecternBlockEntity::getUpdatePacket()
{
    return boost::shared_ptr<ClientboundBlockEntityDataPacket>(
        new ClientboundBlockEntityDataPacket(mPos, 15, mLevel->mDimension->getType()->getId(), getUpdateTag()));
}

CompoundTag* LecternBlockEntity::getUpdateTag()
{
    return save(new CompoundTag());
}

boost::shared_ptr<BlockEntity> LecternBlockEntity::clone()
{
    boost::shared_ptr<LecternBlockEntity> result(new LecternBlockEntity());
    BlockEntity::clone(result);
    return result;
}
