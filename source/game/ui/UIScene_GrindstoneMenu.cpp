#include "game/ui/UIScene_GrindstoneMenu.hpp"

#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/CMinecraftApp.hpp"
#include "game/core/L10N.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Slot.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/ui/FJ_GrindstoneMenu.hpp"
#include "game/ui/GrindstoneMenu.hpp"
#include "game/ui/UILayer.hpp"
#include "game/ui/UIString.hpp"
#include "game/ui/fuiFile.hpp"
#include "game/ui/fuiRenderNode.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"

struct RepairingMenuInitData
{
    boost::shared_ptr<Inventory> inventory;
    Level* level;
    int x;
    int y;
    int z;
    int player;
    bool splitscreen;
};

typedef IUIScene_AbstractContainerMenu Menu;

UIScene_GrindstoneMenu::UIScene_GrindstoneMenu(int type, void* data, UILayer* layer)
    : UIScene_AbstractContainerMenu(type, layer)
{
    RepairingMenuInitData* sceneData = static_cast<RepairingMenuInitData*>(data);
    m_grindstoneMenu = NULL;
    initialiseMovie();
    m_crossVisible = false;
    m_titleLabel.init(UIString(L10N::GetString(IDS_REPAIR_AND_DISENCHANT)));

    Minecraft* minecraft = Minecraft::GetInstance();
    m_grindstoneMenu = new GrindstoneMenu(sceneData->inventory, sceneData->level,
                                          BlockPos(sceneData->x, sceneData->y, sceneData->z),
                                          minecraft->mLocalPlayers[type]);
    m_grindstoneMenu->addSlotListener(this);

    Initialize(false, type, m_grindstoneMenu, true, 3, Menu::ESceneSection_GrindstoneHotbar,
               Menu::ESceneSection_GrindstoneMax, false);
    m_ingredientSlot.addSlots(0, 1);
    m_ingredientSlot2.addSlots(1, 1);
    m_resultSlot.addSlots(2, 1);

    delete sceneData;
    gApp.SetRichPresenceContext(type, 0xc);
}

bool UIScene_GrindstoneMenu::IsSectionSlotList(Menu::ESceneSection section)
{
    return section >= Menu::ESceneSection_GrindstoneHotbar && section <= Menu::ESceneSection_GrindstoneResult;
}

int UIScene_GrindstoneMenu::getSectionColumns(Menu::ESceneSection section)
{
    static const unsigned char columns[] = {9, 9, 1, 1, 1};
    if (!IsSectionSlotList(section))
        return 0;
    return columns[section - Menu::ESceneSection_GrindstoneHotbar];
}

int UIScene_GrindstoneMenu::getSectionRows(Menu::ESceneSection section)
{
    if (section == Menu::ESceneSection_GrindstoneInventory)
        return GetInventoryRows();
    return IsSectionSlotList(section) ? 1 : 0;
}

int UIScene_GrindstoneMenu::getSectionStartOffset(Menu::ESceneSection section)
{
    static const unsigned char offsets[] = {30, 3, 0, 1, 2};
    if (!IsSectionSlotList(section))
        return 0;
    return offsets[section - Menu::ESceneSection_GrindstoneHotbar];
}

unsigned int UIScene_GrindstoneMenu::GetSectionAndSlotInDirection(Menu::ESceneSection section, Menu::ETapState state,
                                                                  int* x, int* y)
{
    Menu::ESceneSection target = section;
    int horizontalOffset = 0;
    Menu::ESceneSection below = m_smallInventory ? Menu::ESceneSection_GrindstoneHotbar
                                                 : Menu::ESceneSection_GrindstoneInventory;
    Menu::ESceneSection above = *x < 4 ? Menu::ESceneSection_GrindstoneIngredient2
                                       : Menu::ESceneSection_GrindstoneResult;

    switch (section)
    {
    case Menu::ESceneSection_GrindstoneHotbar:
        if (state == Menu::ETapState_Down)
            target = *x > 3 ? Menu::ESceneSection_GrindstoneResult : Menu::ESceneSection_GrindstoneIngredient;
        else if (state == Menu::ETapState_Up)
            target = m_smallInventory ? above : Menu::ESceneSection_GrindstoneInventory;
        break;
    case Menu::ESceneSection_GrindstoneInventory:
        if (state == Menu::ETapState_Down)
            target = Menu::ESceneSection_GrindstoneHotbar;
        else if (state == Menu::ETapState_Up)
            target = above;
        break;
    case Menu::ESceneSection_GrindstoneIngredient:
        if (state == Menu::ETapState_Up)
        {
            target = Menu::ESceneSection_GrindstoneHotbar;
            horizontalOffset = 3;
        }
        else if (state == Menu::ETapState_Down)
            target = Menu::ESceneSection_GrindstoneIngredient2;
        else if (state == Menu::ETapState_Left || state == Menu::ETapState_Right)
            target = Menu::ESceneSection_GrindstoneResult;
        break;
    case Menu::ESceneSection_GrindstoneIngredient2:
        if (state == Menu::ETapState_Up)
            target = Menu::ESceneSection_GrindstoneIngredient;
        else if (state == Menu::ETapState_Down)
        {
            target = below;
            horizontalOffset = -3;
        }
        else if (state == Menu::ETapState_Left || state == Menu::ETapState_Right)
            target = Menu::ESceneSection_GrindstoneResult;
        break;
    case Menu::ESceneSection_GrindstoneResult:
        if (state == Menu::ETapState_Up)
        {
            target = Menu::ESceneSection_GrindstoneHotbar;
            horizontalOffset = 4;
        }
        else if (state == Menu::ETapState_Down)
        {
            target = below;
            horizontalOffset = -4;
        }
        else if (state == Menu::ETapState_Left || state == Menu::ETapState_Right)
            target = Menu::ESceneSection_GrindstoneIngredient;
        break;
    default:
        break;
    }

    updateSlotPosition(section, target, state, x, y, horizontalOffset, 0);
    return target;
}

UIControl* UIScene_GrindstoneMenu::getSection(Menu::ESceneSection section)
{
    switch (section)
    {
    case Menu::ESceneSection_GrindstoneHotbar:
        return &m_hotbarList;
    case Menu::ESceneSection_GrindstoneInventory:
        return &m_inventoryList;
    case Menu::ESceneSection_GrindstoneIngredient:
        return &m_ingredientSlot;
    case Menu::ESceneSection_GrindstoneIngredient2:
        return &m_ingredientSlot2;
    case Menu::ESceneSection_GrindstoneResult:
        return &m_resultSlot;
    default:
        return NULL;
    }
}

UIControl_SlotList* UIScene_GrindstoneMenu::getSlotList(Menu::ESceneSection section)
{
    return static_cast<UIControl_SlotList*>(getSection(section));
}

void UIScene_GrindstoneMenu::GetPositionOfSection(Menu::ESceneSection section, _UIVec2D* position)
{
    UIControl* control = getSection(section);
    if (control == NULL)
        return;
    position->x = control->getXPos();
    position->y = control->getYPos();
}

void UIScene_GrindstoneMenu::GetItemScreenData(Menu::ESceneSection section, int slot, _UIVec2D* position,
                                               _UIVec2D* size)
{
    _UIVec2D itemSize;
    UIControl* control = getSection(section);
    if (control != NULL)
    {
        itemSize.x = control->getWidth();
        itemSize.y = control->getHeight();
    }
    if (IsSectionSlotList(section))
    {
        int rows = getSectionRows(section);
        int columns = getSectionColumns(section);
        size->x = itemSize.x / static_cast<float>(columns);
        size->y = itemSize.y / static_cast<float>(rows);
        position->x = static_cast<float>(slot % columns) * size->x;
        position->y = static_cast<float>(slot / columns) * size->y;
        return;
    }
    GetPositionOfSection(section, position);
    size->x = itemSize.x;
    size->y = itemSize.y;
}

void UIScene_GrindstoneMenu::handleSectionClick(Menu::ESceneSection)
{
}

void UIScene_GrindstoneMenu::setSectionSelectedSlot(Menu::ESceneSection section, int slot, int direction, bool wrap)
{
    UIControl_SlotList* list = getSlotList(section);
    if (list != NULL && wrap)
        list->setHighlightSlot(direction * getSectionColumns(section) + slot);
}

void UIScene_GrindstoneMenu::refreshContainer(AbstractContainerMenu*, std::vector<not_null_ptr<ItemInstance> >*)
{
}

void UIScene_GrindstoneMenu::slotChanged(AbstractContainerMenu*, int, not_null_ptr<ItemInstance>)
{
}

void UIScene_GrindstoneMenu::setContainerData(AbstractContainerMenu*, int, int)
{
}

void UIScene_GrindstoneMenu::setAllContainerData(AbstractContainerMenu*, boost::shared_ptr<Container>)
{
}

unsigned int UIScene_GrindstoneMenu::mapElementsAndNames()
{
    UIScene_AbstractContainerMenu::mapElementsAndNames();
    fuiRenderNode* panel = m_mainPanel.getFuiRenderNode();
    m_ingredientSlot.setupControl(this, panel, std::string("Ingredient"));
    m_controls.push_back(&m_ingredientSlot);
    m_ingredientSlot2.setupControl(this, panel, std::string("Ingredient2"));
    m_controls.push_back(&m_ingredientSlot2);
    m_resultSlot.setupControl(this, panel, std::string("Result"));
    m_controls.push_back(&m_resultSlot);
    m_titleLabel.setupControl(this, panel, std::string("TitleText"));
    m_controls.push_back(&m_titleLabel);
    return 1;
}

std::wstring UIScene_GrindstoneMenu::getMoviePath()
{
    return gApp.GetLocalPlayerCount() > 1 ? std::wstring(L"GrindstoneMenuSplit") : std::wstring(L"GrindstoneMenu");
}

void UIScene_GrindstoneMenu::handleReload()
{
    Initialize(true, m_playerId, m_menu, true, 3, Menu::ESceneSection_GrindstoneHotbar,
               Menu::ESceneSection_GrindstoneMax, false);
    m_ingredientSlot.addSlots(0, 1);
    m_ingredientSlot2.addSlots(1, 1);
    m_resultSlot.addSlots(2, 1);
}

void UIScene_GrindstoneMenu::showCross(bool show)
{
    if (m_crossVisible == show)
        return;
    static_cast<FJ_GrindstoneMenu*>(m_movie->getRootNode()->getFuiNode())->ShowRedCross(show);
    m_crossVisible = show;
}

void UIScene_GrindstoneMenu::tick()
{
    UIScene_AbstractContainerMenu::tick();
    bool crossVisible = false;
    if (m_grindstoneMenu->getSlot(0)->hasItem() || m_grindstoneMenu->getSlot(1)->hasItem())
        crossVisible = !m_grindstoneMenu->getSlot(2)->hasItem();
    showCross(crossVisible);
}

int UIScene_GrindstoneMenu::getSceneType()
{
    return EUIScene_GrindstoneMenu;
}
