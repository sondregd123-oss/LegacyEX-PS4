#ifndef GAME_UI_UISCENE_GRINDSTONEMENU_HPP
#define GAME_UI_UISCENE_GRINDSTONEMENU_HPP

#include <string>
#include <vector>
#include <boost/shared_ptr.hpp>

#include "game/item/not_null_ptr.hpp"
#include "game/network/net_minecraft_world_inventory__ContainerListener.hpp"
#include "game/ui/IUIScene_AbstractContainerMenu.hpp"
#include "game/ui/UIControl_Label.hpp"
#include "game/ui/UIControl_SlotList.hpp"
#include "game/ui/UIScene_AbstractContainerMenu.hpp"

class AbstractContainerMenu;
class Container;
class GrindstoneMenu;
class Inventory;
class ItemInstance;
class UILayer;

class UIScene_GrindstoneMenu : public UIScene_AbstractContainerMenu,
                               public net_minecraft_world_inventory::ContainerListener
{
public:
    UIScene_GrindstoneMenu(int type, void* data, UILayer* layer);

    virtual int getSectionColumns(IUIScene_AbstractContainerMenu::ESceneSection section);
    virtual int getSectionRows(IUIScene_AbstractContainerMenu::ESceneSection section);
    virtual void GetPositionOfSection(IUIScene_AbstractContainerMenu::ESceneSection section, _UIVec2D* position);
    virtual void GetItemScreenData(IUIScene_AbstractContainerMenu::ESceneSection section, int slot, _UIVec2D* position,
                                   _UIVec2D* size);
    virtual void handleSectionClick(IUIScene_AbstractContainerMenu::ESceneSection section);
    virtual void setSectionSelectedSlot(IUIScene_AbstractContainerMenu::ESceneSection section, int slot, int direction,
                                        bool wrap);
    virtual unsigned int GetSectionAndSlotInDirection(IUIScene_AbstractContainerMenu::ESceneSection section,
                                                      IUIScene_AbstractContainerMenu::ETapState state, int* x, int* y);
    virtual int getSectionStartOffset(IUIScene_AbstractContainerMenu::ESceneSection section);
    virtual bool IsSectionSlotList(IUIScene_AbstractContainerMenu::ESceneSection section);

    virtual std::wstring getMoviePath();
    virtual unsigned int mapElementsAndNames();
    virtual void handleReload();
    virtual void tick();
    virtual int getSceneType();
    virtual UIControl* getSection(IUIScene_AbstractContainerMenu::ESceneSection section);

    virtual void refreshContainer(AbstractContainerMenu* menu, std::vector<not_null_ptr<ItemInstance> >* items);
    virtual void slotChanged(AbstractContainerMenu* menu, int slot, not_null_ptr<ItemInstance> item);
    virtual void setContainerData(AbstractContainerMenu* menu, int id, int value);
    virtual void setAllContainerData(AbstractContainerMenu* menu, boost::shared_ptr<Container> container);

private:
    UIControl_SlotList* getSlotList(IUIScene_AbstractContainerMenu::ESceneSection section);
    void showCross(bool show);

    GrindstoneMenu* m_grindstoneMenu;
    bool m_crossVisible;
    UIControl_SlotList m_ingredientSlot;
    UIControl_SlotList m_ingredientSlot2;
    UIControl_SlotList m_resultSlot;
    UIControl_Label m_titleLabel;
};

#endif
