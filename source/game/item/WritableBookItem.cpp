#include "game/item/WritableBookItem.hpp"
#include "game/core/StringIds.hpp"

#include "game/data/CompoundTag.hpp"
#include "game/data/ListTag.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/WrittenBookItem.hpp"
#include "game/world/Level.hpp"
#include "game/world/block/BlockState.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/block/LecternBlock.hpp"
#include "game/world/block/LecternBlockEntity.hpp"
#include "game/world/generation/Player.hpp"
#include "platform/pc/PcUpdate114.hpp"

WritableBookItem::WritableBookItem() : Item()
{
    setMaxStackSize(1);
}

InteractionResultHolder WritableBookItem::use(Level* level, boost::shared_ptr<Player> player,
                                              InteractionHand::EInteractionHand hand)
{
    not_null_ptr<ItemInstance> itemInstance = player->getItemInHand(hand);
#ifdef MINECRAFT_PC
    if (PcUpdate114Enabled() && !level->mIsClientSide)
        return InteractionResultHolder(InteractionResult::eInteractionResult_Success, itemInstance);
#endif
    player->openItemInstanceGui(itemInstance, hand, boost::shared_ptr<LecternBlockEntity>());
    return InteractionResultHolder(InteractionResult::eInteractionResult_Success, itemInstance);
}

#ifdef MINECRAFT_PC
InteractionResult::EInteractionResult WritableBookItem::useOn(boost::shared_ptr<Player> player, Level* level,
                                                              const BlockPos& pos, InteractionHand::EInteractionHand hand,
                                                              const Direction* direction, float hitX, float hitY,
                                                              float hitZ, bool simulate)
{
    const BlockState* state = level->getBlockState(pos);
    if (!PcUpdate114Enabled() || simulate || state->getBlock() != Blocks::lectern)
        return Item::useOn(player, level, pos, hand, direction, hitX, hitY, hitZ, simulate);
    if (LecternBlock::tryPlaceBook(level, pos, state, player->getItemInHand(hand)))
        return InteractionResult::eInteractionResult_Success;
    return InteractionResult::eInteractionResult_Fail;
}
#endif

bool WritableBookItem::TestUse(Level* level, boost::shared_ptr<Player> player, InteractionHand::EInteractionHand hand)
{
    return true;
}

bool WritableBookItem::makeSureTagIsValid(CompoundTag* tag)
{
    if (tag == NULL || !tag->contains(WrittenBookItem::TAG_PAGES, Tag::TAG_LIST))
    {
        return false;
    }

    ListTag* pages = tag->getList(WrittenBookItem::TAG_PAGES, Tag::TAG_STRING);
    for (int index = 0; index < pages->size(); ++index)
    {
        std::wstring page = pages->getString(index);
        if (page.size() > 256)
        {
            return false;
        }
    }
    return true;
}

unsigned int WritableBookItem::GetUseTooltip(const ItemTooltipDataHolder& tooltipData)
{
    return IDS_TOOLTIPS_OPEN;
}
