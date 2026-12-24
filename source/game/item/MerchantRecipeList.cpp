#include "game/item/MerchantRecipeList.hpp"

#include "game/core/DataInputStream.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/data/CompoundTag.hpp"
#include "game/core/Mth.hpp"
#include "game/data/ListTag.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/MerchantRecipe.hpp"
#ifdef MINECRAFT_PC
#include "platform/pc/PcUpdate114.hpp"
#endif

static const std::wstring TIER_XP_REQUIREMENTS_KEY(L"TierXpRequirements");

static bool useTradeTiers()
{
#ifdef MINECRAFT_PC
    return PcUpdate114Enabled();
#else
    return false;
#endif
}

MerchantRecipeList::MerchantRecipeList() : std::vector<MerchantRecipe*>()
{
    for (int i = 0; i < TIER_COUNT; ++i)
        mTierXpRequirements[i] = 0;
}

MerchantRecipeList::MerchantRecipeList(CompoundTag* tag) : std::vector<MerchantRecipe*>()
{
    for (int i = 0; i < TIER_COUNT; ++i)
        mTierXpRequirements[i] = 0;
    load(tag);
}

MerchantRecipeList::~MerchantRecipeList()
{
    for (iterator it = std::vector<MerchantRecipe*>::begin(); it != std::vector<MerchantRecipe*>::end(); ++it)
    {
        delete *it;
    }
}

void MerchantRecipeList::load(CompoundTag* tag)
{
    ListTag* recipes = tag->getList(L"Recipes", Tag::TAG_COMPOUND);
    for (int i = 0; i < recipes->size(); ++i)
    {
        std::vector<MerchantRecipe*>::push_back(new MerchantRecipe(recipes->getCompound(i)));
    }

    if (tag->contains(TIER_XP_REQUIREMENTS_KEY, Tag::TAG_INT_ARRAY))
    {
        arrayWithLength<int> requirements = tag->getIntArray(TIER_XP_REQUIREMENTS_KEY);
        for (unsigned int i = 0; i < requirements.length && i < TIER_COUNT; ++i)
            mTierXpRequirements[i] = requirements.data[i];
    }
}

bool MerchantRecipeList::isRequiredItem(not_null_ptr<ItemInstance> supplied, not_null_ptr<ItemInstance> required)
{
    return ItemInstance::isSame(supplied, required);
}

MerchantRecipe* MerchantRecipeList::getRecipeFor(not_null_ptr<ItemInstance> first, not_null_ptr<ItemInstance> second,
                                                 int hint)
{
    if (hint > 0 && hint < std::vector<MerchantRecipe*>::size())
    {
        MerchantRecipe* recipe = std::vector<MerchantRecipe*>::at(hint);
        if (isRequiredItem(first, recipe->getBuyAItem())
            && ((second->isEmpty() && !recipe->hasSecondaryBuyItem())
                || (recipe->hasSecondaryBuyItem() && isRequiredItem(second, recipe->getBuyAItem()))))
        {
            if (first->getCount() >= recipe->getBuyAItem()->getCount()
                && (!recipe->hasSecondaryBuyItem() || second->getCount() >= recipe->getBuyBItem()->getCount()))
            {
                return recipe;
            }
        }
        return NULL;
    }

    for (unsigned int index = 0; index < std::vector<MerchantRecipe*>::size(); ++index)
    {
        MerchantRecipe* recipe = std::vector<MerchantRecipe*>::at(index);
        if (isRequiredItem(first, recipe->getBuyAItem()) && first->getCount() >= recipe->getBuyAItem()->getCount()
            && ((!recipe->hasSecondaryBuyItem() && second->isEmpty())
                || (recipe->hasSecondaryBuyItem() && isRequiredItem(second, recipe->getBuyBItem())
                    && second->getCount() >= recipe->getBuyBItem()->getCount())))
        {
            return recipe;
        }
    }
    return NULL;
}

bool MerchantRecipeList::addIfNewOrBetter(MerchantRecipe* recipe)
{
    bool result = false;
    for (int i = 0; i < std::vector<MerchantRecipe*>::size(); ++i)
    {
        MerchantRecipe* recipe = std::vector<MerchantRecipe*>::at(i);
        if (recipe->isSame(recipe))
        {
            if (recipe->isSameSameButBetter(recipe))
            {
                delete (*this)[i];
                (*this)[i] = recipe;
                result = true;
            }
            return result;
        }
    }
    std::vector<MerchantRecipe*>::push_back(recipe);
    return true;
}

MerchantRecipe* MerchantRecipeList::getMatchingRecipeFor(not_null_ptr<ItemInstance> first,
                                                         not_null_ptr<ItemInstance> second,
                                                         not_null_ptr<ItemInstance> result)
{
    for (unsigned int index = 0; index < std::vector<MerchantRecipe*>::size(); ++index)
    {
        MerchantRecipe* recipe = std::vector<MerchantRecipe*>::at(index);
        if (first->getItem() == recipe->getBuyAItem()->getItem()
            && first->getCount() >= recipe->getBuyAItem()->getCount()
            && result->getItem() == recipe->getSellItem()->getItem())
        {
            if (!recipe->hasSecondaryBuyItem()
                || (!second->isEmpty() && second->getItem() == recipe->getBuyBItem()->getItem()
                    && second->getCount() >= recipe->getBuyBItem()->getCount()))
            {
                return recipe;
            }
        }
    }
    return NULL;
}

void MerchantRecipeList::writeToStream(DataOutputStream* stream)
{
    if (useTradeTiers())
    {
        stream->writeByte(static_cast<unsigned char>(std::vector<MerchantRecipe*>::size()));
        for (unsigned int i = 0; i < std::vector<MerchantRecipe*>::size(); ++i)
        {
            CompoundTag* tag = std::vector<MerchantRecipe*>::at(i)->createTag();
            stream->writeNbt(tag);
            delete tag;
        }
        stream->writeByte(5);
        for (int i = 0; i < 5; ++i)
            stream->writeInt(mTierXpRequirements[i]);
        return;
    }

    stream->writeByte(static_cast<unsigned char>(std::vector<MerchantRecipe*>::size()));
    for (unsigned int i = 0; i < std::vector<MerchantRecipe*>::size(); ++i)
    {
        MerchantRecipe* recipe = std::vector<MerchantRecipe*>::at(i);
        stream->writeItem(recipe->getBuyAItem());
        stream->writeItem(recipe->getSellItem());
        not_null_ptr<ItemInstance> buyB = recipe->getBuyBItem();
        stream->writeBoolean(!buyB->isEmpty());
        if (!buyB->isEmpty())
        {
            stream->writeItem(buyB);
        }
        stream->writeBoolean(recipe->isDeprecated());
        stream->writeInt(recipe->getUses());
        stream->writeInt(recipe->getMaxUses());
    }
}

void MerchantRecipeList::push_back(MerchantRecipe* recipe)
{
    std::vector<MerchantRecipe*>::push_back(recipe);
}

MerchantRecipeList* MerchantRecipeList::createFromStream(DataInputStream* stream)
{
    MerchantRecipeList* result = new MerchantRecipeList();
    if (useTradeTiers())
    {
        int recipeCount = stream->readByte() & 0xff;
        for (int i = 0; i < recipeCount; ++i)
        {
            CompoundTag* tag = stream->readNbt();
            if (tag == NULL)
                continue;
            result->push_back(new MerchantRecipe(tag));
            delete tag;
        }
        int tierCount = stream->readByte() & 0xff;
        for (int i = 0; i < tierCount; ++i)
        {
            int requirement = stream->readInt();
            if (i < TIER_COUNT)
                result->mTierXpRequirements[i] = requirement;
        }
        return result;
    }

    int count = stream->readByte();
    for (int i = 0; i < count; ++i)
    {
        not_null_ptr<ItemInstance> buyA = stream->readItem();
        not_null_ptr<ItemInstance> sell = stream->readItem();
        not_null_ptr<ItemInstance> buyB = ItemInstance::EMPTY;
        if (stream->readBoolean())
        {
            buyB = stream->readItem();
        }
        bool deprecated = stream->readBoolean();
        int uses = stream->readInt();
        int maxUses = stream->readInt();
        MerchantRecipe* recipe = new MerchantRecipe(buyA, buyB, sell, uses, maxUses);
        if (deprecated)
        {
            recipe->enforceDeprecated();
        }
        result->push_back(recipe);
    }
    return result;
}

CompoundTag* MerchantRecipeList::createTag()
{
    CompoundTag* tag = new CompoundTag();
    ListTag* recipes = new ListTag();
    for (unsigned int i = 0; i < std::vector<MerchantRecipe*>::size(); ++i)
    {
        recipes->add(std::vector<MerchantRecipe*>::at(i)->createTag());
    }
    tag->put(L"Recipes", recipes);
    if (useTradeTiers())
    {
        arrayWithLength<int> requirements(TIER_COUNT, true);
        for (int i = 0; i < TIER_COUNT; ++i)
            requirements.data[i] = mTierXpRequirements[i];
        tag->putIntArray(TIER_XP_REQUIREMENTS_KEY, requirements);
    }
    return tag;
}

void MerchantRecipeList::setTierXpRequirement(int tier, int experience)
{
    mTierXpRequirements[Mth::clamp(tier, 0, TIER_COUNT - 1)] = experience;
}

int MerchantRecipeList::getTierXpRequirement(int tier)
{
    return mTierXpRequirements[Mth::clamp(tier, 0, TIER_COUNT - 1)];
}

int MerchantRecipeList::getTierForXp(int experience)
{
    if (experience < mTierXpRequirements[0] || experience < mTierXpRequirements[1])
        return 0;
    if (experience < mTierXpRequirements[2])
        return 1;
    if (experience < mTierXpRequirements[3])
        return 2;
    return experience < mTierXpRequirements[4] ? 3 : 4;
}

void MerchantRecipeList::setSpecialPrice(int specialPrice)
{
    for (unsigned int i = 0; i < std::vector<MerchantRecipe*>::size(); ++i)
        std::vector<MerchantRecipe*>::at(i)->updatePrice(specialPrice);
}

MerchantRecipe* MerchantRecipeList::at(unsigned int index)
{
    return std::vector<MerchantRecipe*>::at(index);
}

MerchantRecipeList::iterator MerchantRecipeList::begin()
{
    return std::vector<MerchantRecipe*>::begin();
}

MerchantRecipeList::iterator MerchantRecipeList::end()
{
    return std::vector<MerchantRecipe*>::end();
}

int MerchantRecipeList::size()
{
    return static_cast<int>(std::vector<MerchantRecipe*>::size());
}

bool MerchantRecipeList::empty()
{
    return std::vector<MerchantRecipe*>::empty();
}

MerchantRecipeList::iterator MerchantRecipeList::erase(iterator position)
{
    delete *position;
    return std::vector<MerchantRecipe*>::erase(position);
}
