#ifndef GAME_ITEM_CROSSBOWITEM_HPP
#define GAME_ITEM_CROSSBOWITEM_HPP

#include <vector>

#include <boost/shared_ptr.hpp>

#include "game/core/InteractionHand.hpp"
#include "game/core/InteractionResultHolder.hpp"
#include "game/item/Item.hpp"
#include "game/item/not_null_ptr.hpp"

class Entity;
class IconRegister;
class ItemInstance;
class ItemTooltipDataHolder;
class Level;
class LivingEntity;
class Player;
class TextureAtlasSprite;

class CrossbowItem : public Item
{
public:
    CrossbowItem();

    virtual unsigned int GetUseTooltip(const ItemTooltipDataHolder& tooltipData);
    virtual InteractionResultHolder use(Level* level, boost::shared_ptr<Player> player,
                                        InteractionHand::EInteractionHand hand);
    virtual void inventoryTick(not_null_ptr<ItemInstance> itemInstance, Level* level, boost::shared_ptr<Entity> entity,
                               int slot, bool selected);
    virtual int getUseAnimation(not_null_ptr<const ItemInstance> itemInstance) const;
    virtual int getUseDuration(not_null_ptr<ItemInstance> itemInstance);
    virtual void releaseUsing(not_null_ptr<ItemInstance> itemInstance, Level* level,
                              boost::shared_ptr<LivingEntity> entity, int timeLeft);
    virtual int getEnchantmentValue();
    virtual void registerIcons(IconRegister* iconRegister);
    virtual TextureAtlasSprite* getLayerIcon(int auxValue, int layer, not_null_ptr<ItemInstance> itemInstance);
    virtual TextureAtlasSprite* getIcon(not_null_ptr<ItemInstance> itemInstance);
    virtual int GetOverrideCount();
    virtual int GetOverrideCountColour();
    virtual TextureAtlasSprite* GetOverrideCountIcon(not_null_ptr<ItemInstance> itemInstance);
    virtual void useTimeDepleted(not_null_ptr<ItemInstance> itemInstance, Level* level,
                                 boost::shared_ptr<LivingEntity> entity);
    virtual void onUseTick(boost::shared_ptr<LivingEntity> entity, Level* level, not_null_ptr<ItemInstance> itemInstance,
                           int remainingTicks);
    virtual bool allowsRepeatUse();

    static bool isCharged(not_null_ptr<ItemInstance> itemInstance);
    static void setCharged(not_null_ptr<ItemInstance> itemInstance, bool charged);
    static int getChargeDuration(not_null_ptr<ItemInstance> itemInstance);
    static float getPowerForTime(int ticks, not_null_ptr<ItemInstance> itemInstance);
    static std::vector<not_null_ptr<ItemInstance> > getChargedProjectiles(not_null_ptr<ItemInstance> itemInstance);

    static bool hasChargedItem(not_null_ptr<ItemInstance> itemInstance);
    static not_null_ptr<ItemInstance> getChargedItem(not_null_ptr<ItemInstance> itemInstance);
    static void setChargedItem(not_null_ptr<ItemInstance> itemInstance, not_null_ptr<ItemInstance> projectile);
    static void clearChargedItem(not_null_ptr<ItemInstance> itemInstance);
    static int getChargeAmount(not_null_ptr<ItemInstance> itemInstance);
    static void setChargeAmount(not_null_ptr<ItemInstance> itemInstance, int amount);

    TextureAtlasSprite* getCurrentIcon(not_null_ptr<ItemInstance> itemInstance, boost::shared_ptr<LivingEntity> entity);

private:
    static not_null_ptr<ItemInstance> findProjectile(boost::shared_ptr<Player> player);
    static not_null_ptr<ItemInstance> getFireworkInHand(boost::shared_ptr<Player> player);
    static void loadProjectiles(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow);
    static void loadProjectile(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow,
                               not_null_ptr<ItemInstance> projectile, bool isCopy);
    static void addChargedProjectile(not_null_ptr<ItemInstance> crossbow, not_null_ptr<ItemInstance> projectile);
    void performShooting(Level* level, boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow);
    void shootProjectile(Level* level, boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow,
                         not_null_ptr<ItemInstance> projectile, float yRot, bool isCopy);
    bool shootFirework(Level* level, boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow,
                       not_null_ptr<ItemInstance> projectile, float yRot);
    void afterShot(boost::shared_ptr<Player> player, not_null_ptr<ItemInstance> crossbow);
    TextureAtlasSprite* getChargedIcon(not_null_ptr<ItemInstance> itemInstance, boost::shared_ptr<LivingEntity> entity);

    TextureAtlasSprite* mIcons[6];
    float mIconProgress;
    bool mStartSoundPlayed;
    bool mMiddleSoundPlayed;
    bool mEndSoundPlayed;
};

#endif
