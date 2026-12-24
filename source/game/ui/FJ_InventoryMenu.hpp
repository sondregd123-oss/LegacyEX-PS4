#ifndef GAME_UI_FJ_INVENTORYMENU_HPP
#define GAME_UI_FJ_INVENTORYMENU_HPP

#include <string>

#include "game/ui/FJ_AbstractContainerDocument.hpp"

class FJ_InventoryMenu : public FJ_AbstractContainerDocument
{
public:
    explicit FJ_InventoryMenu(fuiRenderNode* renderNode);

    static FJ_AbstractContainerDocument* Create(fuiRenderNode* renderNode);
    virtual unsigned int getType();
    void InitEffectsGroup();
    virtual void init(FJ_Event* event);
    virtual void SetSafeZone(int top, int bottom, int left, int right);
    void RepositionEffects();
    virtual void HideInventory();
    void SetClassicCrafting(bool classicCrafting);
    void AddEffect(int effect, const std::wstring& name, int duration);
    unsigned int UpdateEffects(int count, int* effects);
    void ShowArmorSlot(int slot, bool visible);

private:
    FJ_FuiNode* m_armorSlots[4];
    static const int MAX_EFFECT_ENTRIES = 29;
    bool HasEffectEntry(int slot);

    FJ_FuiNode* m_effectNodes[MAX_EFFECT_ENTRIES];
    unsigned char m_effectActive[MAX_EFFECT_ENTRIES];
    unsigned char m_effectRefreshed[MAX_EFFECT_ENTRIES];
    int m_effectEntries;
    int m_effectTopY;
    int m_effectNextY;
    int m_effectBottomY;
    bool m_inventoryHidden;
};

#endif
