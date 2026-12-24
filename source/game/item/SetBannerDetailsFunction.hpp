#ifndef GAME_ITEM_SETBANNERDETAILSFUNCTION_HPP
#define GAME_ITEM_SETBANNERDETAILSFUNCTION_HPP

#include <vector>

#include "game/item/LootItemFunction.hpp"

class ItemInstance;
class LootItemCondition;
class LootTableContext;
class Random;

template <class T>
class not_null_ptr;

class SetBannerDetailsFunction : public LootItemFunction
{
public:
    SetBannerDetailsFunction(std::vector<LootItemCondition*>* conditions, int type);

    virtual not_null_ptr<ItemInstance> apply(const not_null_ptr<ItemInstance>& itemInstance, Random* random,
                                             LootTableContext& context);

private:
    int mType;
};

#endif
