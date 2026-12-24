#include "game/ui/UIScene_CartographyMenu.hpp"

#include <cstring>

#include "game/core/ByteArrayOutputStream.hpp"
#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/CMinecraftApp.hpp"
#include "game/core/CensoredString.hpp"
#include "game/core/ConsoleUIController.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/core/L10N.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/Slot.hpp"
#include "game/core/StringIds.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/Items.hpp"
#include "game/network/CGameNetworkManager.hpp"
#include "game/network/ClientPacketListener.hpp"
#include "game/network/ServerboundCustomPayloadPacket.hpp"
#include "game/ui/CartographyMenu.hpp"
#include "game/ui/FJ_CartographyMenu.hpp"
#include "game/ui/UILayer.hpp"
#include "game/ui/UIString.hpp"
#include "game/ui/fuiFile.hpp"
#include "game/ui/fuiRenderNode.hpp"
#include "game/world/block/Blocks.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "platform/wiiu/CInput.hpp"

extern CInput* g_pInput;
extern ConsoleUIController gConsoleUIController;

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

static const int STATUS_LABEL_IDS[6] = {
    0, IDS_CARTOGRAPHY_TABLE_BASIC_MAP, IDS_CARTOGRAPHY_TABLE_COPY_MAP, IDS_CARTOGRAPHY_TABLE_LOCK_MAP,
    IDS_CARTOGRAPHY_TABLE_ZOOM_OUT, IDS_CARTOGRAPHY_TABLE_RENAME_MAP};

UIScene_CartographyMenu::UIScene_CartographyMenu(int type, void* data, UILayer* layer)
    : UIScene_AbstractContainerMenu(type, layer),
      m_nameUpdateAction(this, &UIScene_CartographyMenu::updateMapName)
{
    RepairingMenuInitData* sceneData = static_cast<RepairingMenuInitData*>(data);
    m_cartographyMenu = NULL;
    m_mapName = boost::shared_ptr<CensoredString>(
        new CensoredString(&m_nameUpdateAction, IDS_STRINGVERIFY_AWAITING_APPROVAL, IDS_STRINGVERIFY_CENSORED));
    m_pendingName = NULL;
    m_status = 0;
    initialiseMovie();
    m_editName.init(UIString(m_mapName->get()), 0);
    m_editName.SetCharLimit(0x1e);
    m_titleLabel.init(UIString(L10N::GetString(IDS_TILE_CARTOGRAPHY_TABLE)));
    m_mapNameLabel.init(UIString(L10N::GetString(IDS_CARTOGRAPHY_TABLE_MAP_NAME)));
    m_mapStatusLabel.init(UIString(L10N::GetString(IDS_CARTOGRAPHY_TABLE_RENAME_MAP)));

    Minecraft* minecraft = Minecraft::GetInstance();
    m_cartographyMenu = new CartographyMenu(sceneData->inventory, sceneData->level,
                                            BlockPos(sceneData->x, sceneData->y, sceneData->z),
                                            minecraft->mLocalPlayers[type]);
    m_cartographyMenu->addSlotListener(this);

    Initialize(false, type, m_cartographyMenu, true, 3, Menu::ESceneSection_CartographyHotbar,
               Menu::ESceneSection_CartographyMax, false);
    m_ingredientSlot.addSlots(0, 1);
    m_ingredientSlot2.addSlots(1, 1);
    m_resultSlot.addSlots(2, 1);

    delete sceneData;
    m_ignoreInput = false;
    gApp.SetRichPresenceContext(type, 0xc);
}

UIScene_CartographyMenu::~UIScene_CartographyMenu()
{
    delete m_pendingName;
    m_pendingName = NULL;
}

bool UIScene_CartographyMenu::IsSectionSlotList(Menu::ESceneSection section)
{
    return section >= Menu::ESceneSection_CartographyHotbar && section <= Menu::ESceneSection_CartographyResult;
}

int UIScene_CartographyMenu::getSectionColumns(Menu::ESceneSection section)
{
    static const unsigned char columns[] = {9, 9, 1, 1, 1};
    if (!IsSectionSlotList(section))
        return 0;
    return columns[section - Menu::ESceneSection_CartographyHotbar];
}

int UIScene_CartographyMenu::getSectionRows(Menu::ESceneSection section)
{
    if (section == Menu::ESceneSection_CartographyInventory)
        return GetInventoryRows();
    return IsSectionSlotList(section) ? 1 : 0;
}

int UIScene_CartographyMenu::getSectionStartOffset(Menu::ESceneSection section)
{
    static const unsigned char offsets[] = {30, 3, 0, 1, 2};
    if (!IsSectionSlotList(section))
        return 0;
    return offsets[section - Menu::ESceneSection_CartographyHotbar];
}

unsigned int UIScene_CartographyMenu::GetSectionAndSlotInDirection(Menu::ESceneSection section, Menu::ETapState state,
                                                                   int* x, int* y)
{
    Menu::ESceneSection target = section;
    int horizontalOffset = 0;
    Menu::ESceneSection below = m_smallInventory ? Menu::ESceneSection_CartographyHotbar
                                                 : Menu::ESceneSection_CartographyInventory;
    Menu::ESceneSection above = *x < 4 ? Menu::ESceneSection_CartographyIngredient2
                                       : Menu::ESceneSection_CartographyResult;

    switch (section)
    {
    case Menu::ESceneSection_CartographyHotbar:
        if (state == Menu::ETapState_Down)
            target = *x < 4 ? Menu::ESceneSection_CartographyName : Menu::ESceneSection_CartographyResult;
        else if (state == Menu::ETapState_Up)
            target = m_smallInventory ? above : Menu::ESceneSection_CartographyInventory;
        break;
    case Menu::ESceneSection_CartographyInventory:
        if (state == Menu::ETapState_Down)
            target = Menu::ESceneSection_CartographyHotbar;
        else if (state == Menu::ETapState_Up)
            target = above;
        break;
    case Menu::ESceneSection_CartographyIngredient:
        if (state == Menu::ETapState_Up)
            target = Menu::ESceneSection_CartographyName;
        else if (state == Menu::ETapState_Down)
            target = Menu::ESceneSection_CartographyIngredient2;
        else if (state == Menu::ETapState_Left || state == Menu::ETapState_Right)
            target = Menu::ESceneSection_CartographyResult;
        break;
    case Menu::ESceneSection_CartographyIngredient2:
        if (state == Menu::ETapState_Up)
            target = Menu::ESceneSection_CartographyIngredient;
        else if (state == Menu::ETapState_Down)
        {
            target = below;
            horizontalOffset = -3;
        }
        else if (state == Menu::ETapState_Left || state == Menu::ETapState_Right)
            target = Menu::ESceneSection_CartographyResult;
        break;
    case Menu::ESceneSection_CartographyResult:
        if (state == Menu::ETapState_Up)
        {
            target = Menu::ESceneSection_CartographyHotbar;
            horizontalOffset = 4;
        }
        else if (state == Menu::ETapState_Down)
        {
            target = below;
            horizontalOffset = -4;
        }
        else if (state == Menu::ETapState_Left || state == Menu::ETapState_Right)
            target = Menu::ESceneSection_CartographyIngredient;
        break;
    case Menu::ESceneSection_CartographyName:
        if (state == Menu::ETapState_Up)
        {
            target = Menu::ESceneSection_CartographyHotbar;
            horizontalOffset = 3;
        }
        else if (state == Menu::ETapState_Down || state == Menu::ETapState_Left)
            target = Menu::ESceneSection_CartographyIngredient;
        else if (state == Menu::ETapState_Right)
            target = Menu::ESceneSection_CartographyResult;
        break;
    default:
        break;
    }

    updateSlotPosition(section, target, state, x, y, horizontalOffset, 0);
    return target;
}

UIControl* UIScene_CartographyMenu::getSection(Menu::ESceneSection section)
{
    switch (section)
    {
    case Menu::ESceneSection_CartographyHotbar:
        return &m_hotbarList;
    case Menu::ESceneSection_CartographyInventory:
        return &m_inventoryList;
    case Menu::ESceneSection_CartographyIngredient:
        return &m_ingredientSlot;
    case Menu::ESceneSection_CartographyIngredient2:
        return &m_ingredientSlot2;
    case Menu::ESceneSection_CartographyResult:
        return &m_resultSlot;
    case Menu::ESceneSection_CartographyName:
        return &m_editName;
    default:
        return NULL;
    }
}

UIControl_SlotList* UIScene_CartographyMenu::getSlotList(Menu::ESceneSection section)
{
    return static_cast<UIControl_SlotList*>(getSection(section));
}

void UIScene_CartographyMenu::GetPositionOfSection(Menu::ESceneSection section, _UIVec2D* position)
{
    UIControl* control = getSection(section);
    if (control == NULL)
        return;
    position->x = control->getXPos();
    position->y = control->getYPos();
}

void UIScene_CartographyMenu::GetItemScreenData(Menu::ESceneSection section, int slot, _UIVec2D* position,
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

void UIScene_CartographyMenu::handleSectionClick(Menu::ESceneSection)
{
}

void UIScene_CartographyMenu::setSectionSelectedSlot(Menu::ESceneSection section, int slot, int direction, bool wrap)
{
    UIControl_SlotList* list = getSlotList(section);
    if (list != NULL && wrap)
        list->setHighlightSlot(direction * getSectionColumns(section) + slot);
}

void UIScene_CartographyMenu::handleOtherClicked(int, Menu::ESceneSection section, int, bool)
{
    if (section != Menu::ESceneSection_CartographyName)
        return;
    handleEditNamePressed();
}

void UIScene_CartographyMenu::handleEditNamePressed()
{
    m_ignoreInput = true;
    g_pInput->RequestKeyboard(L10N::GetString(IDS_TITLE_RENAME), m_editName.getLabel(), m_playerId, 0x1e,
                              KeyboardCompleteCallback, reinterpret_cast<void*>(GetCallbackUniqueId()),
                              C_4JInput::EKeyboardMode_0);
    m_ignoreInput = false;
}

int UIScene_CartographyMenu::KeyboardCompleteCallback(void* data, bool accepted)
{
    unsigned int callbackId = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(data));
    UIScene_CartographyMenu* scene =
        static_cast<UIScene_CartographyMenu*>(gConsoleUIController.GetSceneFromCallbackId(callbackId));
    if (scene == NULL)
        return 0;

    scene->m_ignoreInput = false;
    if (!accepted)
        return 0;

    PendingNameInfo info;
    info.itemName = Minecraft::GetInstance()->mLocalPlayers[scene->m_playerId]->getUUID();
    wchar_t buffer[128];
    std::memset(buffer, 0, sizeof(buffer));
    g_pInput->GetText(buffer, 0x7f);
    info.name = buffer;

    delete scene->m_pendingName;
    scene->m_pendingName = new PendingNameInfo(info);
    return 0;
}

void UIScene_CartographyMenu::updateMapName()
{
    Slot* slot = m_cartographyMenu->getSlot(0);
    bool censored = gApp.IsConsoleChatCensored();
    std::wstring name = m_mapName->get();
    not_null_ptr<ItemInstance> item = slot->getItem();
    if (m_mapName->checkParentalFilter() == 0 && item.get() != NULL)
        name = item->getItem()->getName(item);
    m_editName.setLabel(UIString(name), false, false);
    m_cartographyMenu->setItemName(m_mapName->raw(), censored);
    if (slot->hasItem())
    {
        ByteArrayOutputStream bytes;
        DataOutputStream output(&bytes);
        output.writeUTF(m_mapName->raw());
        std::wstring channel = censored ? ServerboundCustomPayloadPacket::SET_RENAME_MAP_PACKET
                                        : ServerboundCustomPayloadPacket::SET_MAP_NAME_PACKET;
        Minecraft::GetInstance()->getConnection(getPad())->send(boost::shared_ptr<ServerboundCustomPayloadPacket>(
            new ServerboundCustomPayloadPacket(channel, bytes.toByteArray())));
    }
}

void UIScene_CartographyMenu::refreshContainer(AbstractContainerMenu* menu, std::vector<not_null_ptr<ItemInstance> >*)
{
    slotChanged(menu, 0, menu->getSlot(0)->getItem());
}

void UIScene_CartographyMenu::slotChanged(AbstractContainerMenu*, int slot, not_null_ptr<ItemInstance> item)
{
    if (slot == 0)
    {
        if (!item->isEmpty())
            m_mapName->set(item->getHoverNameUnfiltered(), item->getOwnerUUID(), item->wasCreatedByRestrictedPlayer(),
                           item->wasCreatedOnHost());
        else
            m_mapName->set(std::wstring(L""), std::wstring(L""), false, true);
    }
    int status = getStatus();
    if (status < 0 || status > 5)
        return;
    std::wstring label = status == 0 ? std::wstring(L"") : std::wstring(L10N::GetString(STATUS_LABEL_IDS[status]));
    m_mapStatusLabel.setLabel(UIString(label), true, false);
}

void UIScene_CartographyMenu::setContainerData(AbstractContainerMenu*, int, int)
{
}

void UIScene_CartographyMenu::setAllContainerData(AbstractContainerMenu*, boost::shared_ptr<Container>)
{
}

int UIScene_CartographyMenu::getStatus()
{
    Item* map = m_cartographyMenu->getSlot(0)->getItem()->getItem();
    not_null_ptr<ItemInstance> additional = m_cartographyMenu->getSlot(1)->getItem();
    if (map == Items::filledMap)
    {
        if (additional->getItem() == Items::map)
            return 2;
        if (additional->getItem() == Item::byBlock(Blocks::glass_pane))
            return 3;
        if (additional->getItem() == Items::paper)
            return 4;
    }
    if (!m_cartographyMenu->getSlot(2)->hasItem())
        return 0;
    if (map == Items::filledMap && additional->isEmpty())
        return 5;
    return 1;
}

unsigned int UIScene_CartographyMenu::mapElementsAndNames()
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
    m_mapNameLabel.setupControl(this, panel, std::string("MapNameText"));
    m_controls.push_back(&m_mapNameLabel);
    m_mapStatusLabel.setupControl(this, panel, std::string("MapStatusText"));
    m_controls.push_back(&m_mapStatusLabel);
    m_editName.setupControl(this, panel, std::string("MapTextInput"));
    m_controls.push_back(&m_editName);
    return 1;
}

std::wstring UIScene_CartographyMenu::getMoviePath()
{
    return gApp.GetLocalPlayerCount() > 1 ? std::wstring(L"CartographyMenuSplit") : std::wstring(L"CartographyMenu");
}

void UIScene_CartographyMenu::handleReload()
{
    Initialize(true, m_playerId, m_menu, true, 3, Menu::ESceneSection_CartographyHotbar,
               Menu::ESceneSection_CartographyMax, false);
    m_ingredientSlot.addSlots(0, 1);
    m_ingredientSlot2.addSlots(1, 1);
    m_resultSlot.addSlots(2, 1);
}

void UIScene_CartographyMenu::tick()
{
    UIScene_AbstractContainerMenu::tick();
    if (m_pendingName != NULL)
    {
        m_mapName->set(m_pendingName->name, m_pendingName->itemName, gApp.IsConsoleChatCensored(),
                       CGameNetworkManager::sInstance.IsHost());
        delete m_pendingName;
        m_pendingName = NULL;
    }
    int status = getStatus();
    if (m_status != status)
    {
        static_cast<FJ_CartographyMenu*>(m_movie->getRootNode()->getFuiNode())->SetStatus(status);
        m_status = status;
    }
}

void UIScene_CartographyMenu::handleDestroy()
{
    g_pInput->DestroyKeyboard();
    UIScene_AbstractContainerMenu::handleDestroy();
}

int UIScene_CartographyMenu::getSceneType()
{
    return EUIScene_CartographyMenu;
}
