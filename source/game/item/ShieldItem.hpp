#ifndef GAME_ITEM_SHIELDITEM_HPP
#define GAME_ITEM_SHIELDITEM_HPP

#include <boost/shared_ptr.hpp>

#include "game/item/Item.hpp"
#include "game/item/not_null_ptr.hpp"

class BlockPos;
class BlockState;
class DamageSource;
class Entity;
class HtmlString;
class ItemInstance;
class Level;
class LivingEntity;
class Player;

class ShieldItem : public Item
{
public:
    ShieldItem();

    virtual bool mineBlock(not_null_ptr<ItemInstance> itemInstance, Level* level, const BlockState* state,
                           const BlockPos& pos, boost::shared_ptr<LivingEntity> entity);
    virtual void inventoryTick(not_null_ptr<ItemInstance> itemInstance, Level* level, boost::shared_ptr<Entity> entity,
                               int slot, bool selected);
    virtual int getUseAnimation(not_null_ptr<const ItemInstance> itemInstance) const;
    virtual int getUseDuration(not_null_ptr<ItemInstance> itemInstance);
    virtual void appendHoverText(not_null_ptr<ItemInstance> itemInstance, boost::shared_ptr<Player> player,
                                 std::vector<HtmlString>* lines, bool advanced);
    virtual bool isFoil(not_null_ptr<ItemInstance> itemInstance);
    virtual bool isValidRepairItem(not_null_ptr<ItemInstance> itemInstance, not_null_ptr<ItemInstance> repairItem);

    static bool canBlock(const DamageSource* source);
};

#endif
