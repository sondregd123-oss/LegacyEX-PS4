#include "game/ui/UIScene_TradingMenu.hpp"
#include "game/core/StringIds.hpp"

#include "game/core/ByteArrayOutputStream.hpp"
#include "game/core/CMinecraftApp.hpp"
#include "game/core/CConsoleMinecraftApp.hpp"
#include "game/core/ConsoleUIController.hpp"
#include "game/core/DataOutputStream.hpp"
#include "game/core/HtmlString.hpp"
#include "game/core/L10N.hpp"
#include "game/core/GameModeConstraints.hpp"
#include "game/core/Merchant.hpp"
#include "game/core/Rarity.hpp"
#include "game/core/Minecraft.hpp"
#include "game/core/StringUtils.hpp"
#include "game/item/Inventory.hpp"
#include "game/item/Item.hpp"
#include "game/item/ItemInstance.hpp"
#include "game/item/MerchantRecipe.hpp"
#include "game/item/MerchantRecipeList.hpp"
#include "game/core/Slot.hpp"
#include "game/minigame/Tutorial.hpp"
#include "game/network/ClientPacketListener.hpp"
#include "game/network/ServerboundCustomPayloadPacket.hpp"
#include "game/network/TradeItemPacket.hpp"
#include "game/ui/FJ_TradingMenu.hpp"
#include "game/ui/MerchantMenu.hpp"
#include "game/ui/fuiFile.hpp"
#include "game/ui/fuiRenderNode.hpp"
#include "game/ui/fuiRect.hpp"
#include "game/world/generation/MultiPlayerGameMode.hpp"
#include "game/world/generation/MultiplayerLocalPlayer.hpp"
#include "game/world/generation/Player.hpp"
#include "game/core/GameSettings.hpp"

#include <cstdio>
#include <cwchar>

#include "game/core/Mth.hpp"

#ifdef MINECRAFT_PC
static const int CLICK_TRADE_BAR = 0;
static const int CLICK_SCROLL_LEFT = 1;
static const int CLICK_SCROLL_RIGHT = 2;
#endif

extern ConsoleUIController gConsoleUIController;

struct TradingMenuData
{
    boost::shared_ptr<Inventory> inventory;
    boost::shared_ptr<Merchant> merchant;
    Level* level;
};

UIScene_TradingMenu::UIScene_TradingMenu(int iPad, void* initData, UILayer* layer)
    : UIScene(iPad, layer),
      m_merchant(),
      m_trades(),
      m_mainPanel(),
      m_tradingBar(),
      m_request1(),
      m_request2(),
      m_hotBar(),
      m_inventory(),
      m_inventoryLabel(),
      m_villagerText(),
      m_requiredLabel(),
      m_request1Label(),
      m_request2Label(),
      m_result(),
      m_tradingLevelLabel(),
      m_ps4Menu(false),
      m_hasTradeTiers(false),
      m_barSlots(7)
{
    initialiseMovie();
    m_tradeCount = 0;
    m_tradeFocusSet = false;
    m_scrollRightShown = true;
    m_merchantMenu = NULL;
    m_tradeRow = 0;
    m_tradeOffset = 0;
    m_scrollLeftShown = true;
    m_villagerText.init(UIString(L""));
    m_inventoryLabel.init(UIString(L10N::GetString(IDS_INVENTORY)));
    m_requiredLabel.init(UIString(L10N::GetString(IDS_REQUIRED_ITEMS_FOR_TRADE)));
    m_request1Label.init(UIString(L""));
    m_request2Label.init(UIString(L""));
    m_tradingLevelLabel.init(UIString(L""));

    TradingMenuData* sceneData = static_cast<TradingMenuData*>(initData);
    m_merchant = sceneData->merchant;

    if (Minecraft::GetInstance()->mGameModes[iPad] != 0)
    {
        Tutorial* tutorial = Minecraft::GetInstance()->mGameModes[iPad]->getTutorial();
        if (tutorial != 0)
        {
            m_previousTutorialState = tutorial->currentState;
            tutorial->changeTutorialState(eTutorial_State_TradingMenu, this);
        }
    }

    m_merchantMenu = new MerchantMenu(sceneData->inventory, sceneData->merchant, sceneData->level);
    Minecraft::GetInstance()->mLocalPlayers[m_playerId].get()->mContainerMenu = m_merchantMenu;

    addSlotLists(false);
    if (m_ps4Menu)
    {
        FJ_TradingMenu* document = static_cast<FJ_TradingMenu*>(m_movie->getRootNode()->getFuiNode());
        m_hasTradeTiers = m_merchant.get()->hasTradeTiers();
        if (!m_hasTradeTiers)
            document->ShowExperienceBar(false);
        document->ShowRequest2(m_merchant.get()->usesSecondRequest());
    }

    delete sceneData;

#ifdef MINECRAFT_PC
    tradeBarClick.setId(CLICK_TRADE_BAR);
    scrollLeftClick.setId(CLICK_SCROLL_LEFT);
    scrollRightClick.setId(CLICK_SCROLL_RIGHT);
    gConsoleUIController.TouchBoxRebuild(this);
#endif

    gConsoleUIController.OverrideSFX(m_playerId, 0, true);
    gConsoleUIController.OverrideSFX(m_playerId, 0x14, true);
    gConsoleUIController.OverrideSFX(m_playerId, 0xb, true);
    gConsoleUIController.OverrideSFX(m_playerId, 10, true);
    gConsoleUIController.OverrideSFX(m_playerId, 7, true);
    gConsoleUIController.OverrideSFX(m_playerId, 6, true);
    gConsoleUIController.OverrideSFX(m_playerId, 4, true);
    gConsoleUIController.OverrideSFX(m_playerId, 5, true);
    gApp.SetRichPresenceContext(iPad, 0xd);
}

UIScene_TradingMenu::~UIScene_TradingMenu()
{
    delete m_merchantMenu;
    if (Minecraft::GetInstance()->mLocalPlayers[m_playerId].get() != 0)
    {
        if (Minecraft::GetInstance()->mLocalPlayers[m_playerId].get()->mContainerMenu->m_containerId
            == m_merchantMenu->m_containerId)
            Minecraft::GetInstance()->mLocalPlayers[m_playerId].get()->closeContainer();
    }
}

unsigned int UIScene_TradingMenu::mapElementsAndNames()
{
    UIScene::mapElementsAndNames();
    fuiRenderNode* currentNode = m_movie->getRootNode();
    {
        m_mainPanel.setupControl(this, currentNode, std::string("MainPanel"));
        m_controls.push_back(&m_mainPanel);
    }
    {
        fuiRenderNode* parentNode = currentNode;
        currentNode = m_mainPanel.getFuiRenderNode();
        {
            m_tradingBar.setupControl(this, currentNode, std::string("TradingBar"));
            m_controls.push_back(&m_tradingBar);
        }
#ifdef MINECRAFT_PC
        if (tradeBarClick.setupControl(this, currentNode, std::string("TradingBar")))
            m_controls.push_back(&tradeBarClick);
        if (scrollLeftClick.setupControl(this, currentNode, std::string("ScrollLeft")))
            m_controls.push_back(&scrollLeftClick);
        if (scrollRightClick.setupControl(this, currentNode, std::string("ScrollRight")))
            m_controls.push_back(&scrollRightClick);
#endif
        {
            m_request1.setupControl(this, currentNode, std::string("Request1"));
            m_controls.push_back(&m_request1);
        }
        {
            m_request2.setupControl(this, currentNode, std::string("Request2"));
            m_controls.push_back(&m_request2);
        }
        {
            m_villagerText.setupControl(this, currentNode, std::string("VillagerText"));
            m_controls.push_back(&m_villagerText);
        }
        {
            m_requiredLabel.setupControl(this, currentNode, std::string("RequiredLabel"));
            m_controls.push_back(&m_requiredLabel);
        }
        {
            m_request1Label.setupControl(this, currentNode, std::string("Request1Label"));
            m_controls.push_back(&m_request1Label);
        }
        {
            m_request2Label.setupControl(this, currentNode, std::string("Request2Label"));
            m_controls.push_back(&m_request2Label);
        }
        {
            m_hotBar.setupControl(this, currentNode, std::string("HotBar"));
            m_controls.push_back(&m_hotBar);
        }
        {
            m_inventory.setupControl(this, currentNode, std::string("Inventory"));
            m_controls.push_back(&m_inventory);
        }
        {
            m_inventoryLabel.setupControl(this, currentNode, std::string("InventoryLabel"));
            m_controls.push_back(&m_inventoryLabel);
        }
        if (m_result.setupControl(this, currentNode, std::string("Result")))
        {
            m_controls.push_back(&m_result);
            m_tradingLevelLabel.setupControl(this, currentNode, std::string("TradingLevelLabel"));
            m_controls.push_back(&m_tradingLevelLabel);
            m_ps4Menu = true;
            m_barSlots = 10;
        }
        currentNode = parentNode;
    }
    return 1;
}

std::wstring UIScene_TradingMenu::getMoviePath()
{
    return gApp.GetLocalPlayerCount() > 1 ? std::wstring(L"TradingMenuSplit") : std::wstring(L"TradingMenu");
}

void UIScene_TradingMenu::updateTooltips()
{
    gConsoleUIController.SetTooltips(m_playerId, (int)IDS_TOOLTIPS_TRADE, IDS_TOOLTIPS_BACK, -1, -1, -1, -1, -1, -1, -1,
                                     -1, -1, -1, -1, -1, -1, -1, false, false);
}

void UIScene_TradingMenu::handleDestroy()
{
    Minecraft* minecraft = Minecraft::GetInstance();
    if (minecraft->mGameModes[m_playerId] != 0)
    {
        Minecraft* current = Minecraft::GetInstance();
        if (current->mGameModes[m_playerId] != 0)
        {
            Tutorial* tutorial = current->mGameModes[m_playerId]->getTutorial();
            if (tutorial != 0)
                tutorial->changeTutorialState(m_previousTutorialState, 0);
        }
    }

    if (minecraft->mLocalPlayers[m_playerId])
        minecraft->mLocalPlayers[m_playerId].get()->closeContainer();

    gConsoleUIController.OverrideSFX(m_playerId, 0, false);
    gConsoleUIController.OverrideSFX(m_playerId, 0x14, false);
    gConsoleUIController.OverrideSFX(m_playerId, 0xb, false);
    gConsoleUIController.OverrideSFX(m_playerId, 10, false);
    gConsoleUIController.OverrideSFX(m_playerId, 7, false);
    gConsoleUIController.OverrideSFX(m_playerId, 6, false);
    gConsoleUIController.OverrideSFX(m_playerId, 4, false);
    gConsoleUIController.OverrideSFX(m_playerId, 5, false);
}

std::vector<HtmlString>* UIScene_TradingMenu::GetItemDescription(not_null_ptr<ItemInstance> item)
{
    std::vector<HtmlString>* lines = item.get()->getTooltipLines(boost::shared_ptr<Player>(), false);
    if (!lines->empty())
    {
        ItemInstance* instance = item.get();
        lines->at(0).mColour = instance->getRarity()->colour;
    }
    return lines;
}

bool UIScene_TradingMenu::isLocked(MerchantRecipe* recipe)
{
    return recipe->getTier() > m_merchant.get()->getTradeTier();
}

void UIScene_TradingMenu::addLevelLine(std::vector<HtmlString>* description, MerchantRecipe* recipe)
{
    if (!m_merchant.get()->hasTradeTiers())
        return;
    static const int tierNames[5] = {IDS_TRADING_LEVEL_NOVICE, IDS_TRADING_LEVEL_APPRENTICE,
                                     IDS_TRADING_LEVEL_JOURNEYMAN, IDS_TRADING_LEVEL_EXPERT, IDS_TRADING_LEVEL_MASTER};
    int tier = Mth::clamp(recipe->getTier(), 0, 4);
    wchar_t number[8];
    swprintf(number, 8, L"%d", tier + 1);
    std::wstring level = replaceAll(std::wstring(L10N::GetString(IDS_TRADING_LEVEL)), std::wstring(L"%s"), number);
    level += L" - ";
    level += L10N::GetString(tierNames[tier]);
    description->insert(description->begin(),
                        HtmlString(level, isLocked(recipe) ? eMinecraftColour_HTMLColor_c : eMinecraftColour_HTMLColor_7,
                                   false, false, 0));
}

bool UIScene_TradingMenu::canMake(MerchantRecipe* recipe)
{
    bool canMake = false;
    if (recipe != 0)
    {
        if (recipe->isDeprecated() || isLocked(recipe))
            return false;

        not_null_ptr<ItemInstance> buyA = recipe->getBuyAItem();
        not_null_ptr<ItemInstance> buyB = recipe->getBuyBItem();

        boost::shared_ptr<Player> player = Minecraft::GetInstance()->mLocalPlayers[m_playerId];

        const int matchesA = player.get()->mInventory.get()->countMatches(buyA);
        const bool haveEnoughA = (matchesA > 0) ? !(matchesA < buyA.get()->getCount()) : buyA.get()->isEmpty();

        const int matchesB = player.get()->mInventory.get()->countMatches(buyB);
        if (matchesB > 0)
            canMake = haveEnoughA && matchesB >= buyB.get()->getCount();
        else
            canMake = haveEnoughA && buyB.get()->isEmpty();
    }
    return canMake;
}

void UIScene_TradingMenu::setTradeRedBox(int trade, bool show)
{
    m_tradingBar.showSlotRedBox(trade, show);
}

void UIScene_TradingMenu::setTitle(const std::wstring& title)
{
    m_villagerText.setLabel(UIString(title), false, false);
}

void UIScene_TradingMenu::setOfferDescription(std::vector<HtmlString>* description)
{
    std::wstring composed = HtmlString::Compose(description);
    fuiRenderNode* root = m_movie->getRootNode();
    static_cast<FJ_TradingMenu*>(root->getFuiNode())->SetOfferDescription(composed);
}

void UIScene_TradingMenu::setRequest1Name(const std::wstring& name)
{
    m_request1Label.setLabel(UIString(name), false, false);
}

void UIScene_TradingMenu::setRequest2Name(const std::wstring& name)
{
    m_request2Label.setLabel(UIString(name), false, false);
}

void UIScene_TradingMenu::setRequest1RedBox(bool show)
{
    m_request1.showSlotRedBox(0, show);
}

void UIScene_TradingMenu::setRequest2RedBox(bool show)
{
    m_request2.showSlotRedBox(0, show);
}

void UIScene_TradingMenu::addSlotLists(bool reload)
{
    if (!m_ps4Menu)
    {
        m_request1.addSlots(0x27, 1);
        m_request2.addSlots(0x28, 1);
        m_tradingBar.addSlots(0x29, 7);
        m_inventory.addSlots(3, 0x1b);
        m_hotBar.addSlots(0x1e, 9);
        return;
    }
    m_request1.addSlots(0x27, 1);
    if (reload || m_merchant.get()->usesSecondRequest())
        m_request2.addSlots(0x28, 1);
    m_result.addSlots(0x29, 1);
    m_tradingBar.addSlots(0x2a, 10);
    m_inventory.addSlots(3, 0x1b);
    m_hotBar.addSlots(0x1e, 9);
}

bool UIScene_TradingMenu::canAfford(MerchantRecipe* recipe)
{
    if (recipe == 0)
        return false;
    not_null_ptr<ItemInstance> buyA = recipe->getBuyAItem();
    not_null_ptr<ItemInstance> buyB = recipe->getBuyBItem();
    boost::shared_ptr<Player> player = Minecraft::GetInstance()->mLocalPlayers[m_playerId];

    const int matchesA = player.get()->mInventory.get()->countMatches(buyA);
    const bool haveEnoughA = (matchesA > 0) ? buyA.get()->getCount() <= matchesA : buyA.get()->isEmpty();
    const int matchesB = player.get()->mInventory.get()->countMatches(buyB);
    if (matchesB > 0)
        return haveEnoughA && buyB.get()->getCount() <= matchesB;
    return haveEnoughA && buyB.get()->isEmpty();
}

float UIScene_TradingMenu::getExperiencePreview(MerchantRecipe* recipe)
{
    Merchant* merchant = m_merchant.get();
    int tier = merchant->getTradeTier();
    if (tier == 4)
        return 1.0f;
    MerchantRecipeList* offers = merchant->getOffers(Minecraft::GetInstance()->mLocalPlayers[m_playerId]);
    int start = offers->getTierXpRequirement(tier);
    int end = offers->getTierXpRequirement(tier + 1);
    if (end == start)
        return 1.0f;
    float preview = merchant->getTradeProgress()
                    + static_cast<float>(recipe->getTraderExp()) / static_cast<float>(end - start);
    return preview < 1.0f ? preview : 1.0f;
}

void UIScene_TradingMenu::updateDisplay114()
{
    static const int tierNames[5] = {IDS_TRADING_LEVEL_NOVICE, IDS_TRADING_LEVEL_APPRENTICE,
                                     IDS_TRADING_LEVEL_JOURNEYMAN, IDS_TRADING_LEVEL_EXPERT, IDS_TRADING_LEVEL_MASTER};
    int tooltipHint = -1;
    Merchant* merchant = m_merchant.get();
    FJ_TradingMenu* document = static_cast<FJ_TradingMenu*>(m_movie->getRootNode()->getFuiNode());
    MerchantRecipeList* offers = merchant->getOffers(Minecraft::GetInstance()->mLocalPlayers[m_playerId]);

    if (offers != 0)
    {
        const int merchantTier = merchant->getTradeTier();
        m_trades.clear();
        int bestIndex = 0x7fffffff;
        int index = 0;
        for (MerchantRecipeList::iterator it = offers->begin(); it != offers->end(); ++it)
        {
            if ((*it)->getTier() <= merchantTier + 1)
            {
                m_trades.push_back(std::make_pair(*it, index));
                if (index < bestIndex)
                    bestIndex = index;
            }
            ++index;
        }

        if (!m_tradeFocusSet && bestIndex != 0 && static_cast<unsigned int>(bestIndex) < offers->size())
        {
            m_merchantMenu->setSelectionHint(bestIndex);

            ByteArrayOutputStream byteStream;
            DataOutputStream dataStream(&byteStream);
            dataStream.writeInt(bestIndex);

            ClientPacketListener* connection = Minecraft::GetInstance()->getConnection(m_playerId);
            connection->send(boost::shared_ptr<Packet>(new ServerboundCustomPayloadPacket(
                ServerboundCustomPayloadPacket::TRADER_SELECTION_PACKET, byteStream.toByteArray())));
        }

        if (m_trades.size() < static_cast<unsigned int>(m_tradeOffset + m_barSlots))
        {
            const int newOffset = static_cast<int>(m_trades.size()) - m_barSlots;
            m_tradeOffset = newOffset < 0 ? 0 : newOffset;
        }

        for (int slot = 0; slot < m_barSlots; ++slot)
        {
            const unsigned int tradeIndex = static_cast<unsigned int>(m_tradeOffset + slot);
            if (tradeIndex < m_trades.size())
            {
                MerchantRecipe* recipe = m_trades.at(tradeIndex).first;
                if (recipe->getTier() > merchantTier)
                {
                    m_tradingBar.showSlotPadlock(slot, true);
                    continue;
                }
                if (recipe->isDeprecated())
                {
                    m_tradingBar.showSlotCross(slot, true);
                    continue;
                }
                if (!canAfford(recipe))
                {
                    m_tradingBar.showSlotRedBox(slot, true);
                    continue;
                }
            }
            m_tradingBar.showSlotPadlock(slot, false);
            m_tradingBar.showSlotCross(slot, false);
            m_tradingBar.showSlotRedBox(slot, false);
        }

        if (static_cast<unsigned int>(m_tradeRow + m_tradeOffset) < m_trades.size())
        {
            MerchantRecipe* recipe = m_trades.at(m_tradeRow + m_tradeOffset).first;
            if (!recipe->getSellItem().get()->isEmpty())
                setOfferDescription(GetItemDescription(recipe->getSellItem()));

            const int tier = Mth::clamp(recipe->getTier(), 0, 4);
            wchar_t number[8];
            swprintf(number, 8, L"%d", recipe->getTier() + 1);
            std::wstring level = replaceAll(std::wstring(L10N::GetString(IDS_TRADING_LEVEL)), std::wstring(L"%s"), number);
            level += L"\n";
            level += L10N::GetString(tierNames[tier]);
            m_tradingLevelLabel.setLabel(UIString(level), false, false);

            not_null_ptr<ItemInstance> buyA = recipe->getBuyAItem();
            not_null_ptr<ItemInstance> buyB = recipe->getBuyBItem();
            boost::shared_ptr<Player> player = Minecraft::GetInstance()->mLocalPlayers[m_playerId];
            const int matchesA = player.get()->mInventory.get()->countMatches(buyA);
            bool haveEnoughA;
            if (matchesA < 1)
            {
                setRequest1RedBox(true);
                haveEnoughA = false;
            }
            else
            {
                setRequest1RedBox(matchesA < buyA.get()->getCount());
                haveEnoughA = buyA.get()->getCount() <= matchesA;
            }

            bool canTrade = false;
            const int matchesB = player.get()->mInventory.get()->countMatches(buyB);
            if (matchesB < 1)
            {
                setRequest2RedBox(!buyB.get()->isEmpty());
                canTrade = haveEnoughA && buyB.get()->isEmpty();
            }
            else
            {
                setRequest2RedBox(matchesB < buyB.get()->getCount());
                canTrade = haveEnoughA && buyB.get()->getCount() <= matchesB;
            }

            if (recipe->getTier() <= merchantTier && canTrade && !recipe->isDeprecated())
                tooltipHint = IDS_TOOLTIPS_TRADE;

            m_result.showSlotRedBox(0, !canAfford(recipe));
            document->ShowPadlock(m_tradingBar.getSlotPadlock(m_tradeRow));
            document->ShowRedCross(m_tradingBar.getSlotCross(m_tradeRow));
            if (m_hasTradeTiers)
                document->SetExperience(merchant->getTradeProgress(), getExperiencePreview(recipe));
        }
        else
        {
            m_tradingLevelLabel.setLabel(UIString(L""), false, false);
            setRequest1RedBox(false);
            setRequest2RedBox(false);
            m_result.showSlotPadlock(0, false);
            m_result.showSlotRedBox(0, false);
            m_result.showSlotCross(0, false);
            document->ShowPadlock(false);
            document->ShowRedCross(false);
            std::vector<HtmlString> emptyDescription;
            setOfferDescription(&emptyDescription);
            if (m_hasTradeTiers)
                document->SetExperience(merchant->getTradeProgress(), 0.0f);
        }

        std::wstring title = merchant->getDisplayName();
        if (m_hasTradeTiers)
        {
            wchar_t number[8];
            swprintf(number, 8, L"%d", merchantTier + 1);
            title = replaceAll(std::wstring(L10N::GetString(IDS_TRADING_LEVEL)), std::wstring(L"%s"), number) + L" - "
                    + title;
        }
        setTitle(title);
        m_tradeFocusSet = true;
    }

    gConsoleUIController.SetTooltips(m_playerId, tooltipHint, IDS_TOOLTIPS_EXIT, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                                     -1, -1, -1, -1, false, false);
}

void UIScene_TradingMenu::updateDisplay()
{
    if (m_ps4Menu)
    {
        updateDisplay114();
        return;
    }

    int tooltipHint = -1;

    MerchantRecipeList* offers = m_merchant.get()->getOffers(Minecraft::GetInstance()->mLocalPlayers[m_playerId]);

    if (offers != 0)
    {
        m_trades.clear();
        int bestIndex = 0x7fffffff;
        int index = 0;
        for (MerchantRecipeList::iterator it = offers->begin(); it != offers->end(); ++it)
        {
            MerchantRecipe* recipe = *it;
            if (!recipe->isDeprecated() && recipe->getTier() <= m_merchant.get()->getTradeTier() + 1)
            {
                m_trades.push_back(std::make_pair(recipe, index));
                if (index < bestIndex)
                    bestIndex = index;
            }
            ++index;
        }

        if (!m_tradeFocusSet && bestIndex != 0 && static_cast<unsigned int>(bestIndex) < offers->size())
        {
            m_merchantMenu->setSelectionHint(bestIndex);

            ByteArrayOutputStream byteStream;
            DataOutputStream dataStream(&byteStream);
            dataStream.writeInt(bestIndex);

            ClientPacketListener* connection = Minecraft::GetInstance()->getConnection(m_playerId);
            connection->send(boost::shared_ptr<Packet>(new ServerboundCustomPayloadPacket(
                ServerboundCustomPayloadPacket::TRADER_SELECTION_PACKET, byteStream.toByteArray())));
        }

        if (m_trades.size() < static_cast<unsigned int>(m_tradeOffset + 7))
        {
            const int newOffset = static_cast<int>(m_trades.size()) - 7;
            m_tradeOffset = newOffset < 0 ? 0 : newOffset;
        }

        for (int slot = 0; slot < 7; ++slot)
        {
            bool redBox = false;
            const int tradeIndex = m_tradeOffset + slot;
            if (!m_trades.empty() && static_cast<unsigned int>(tradeIndex) < m_trades.size())
                redBox = !canMake(m_trades.at(tradeIndex).first);
            setTradeRedBox(slot, redBox);
        }

        if (m_trades.empty() || static_cast<unsigned int>(m_tradeRow + m_tradeOffset) >= m_trades.size())
        {
            setTitle(m_merchant.get()->getDisplayName());
            setRequest1Name(std::wstring(L""));
            setRequest2Name(std::wstring(L""));
            setRequest1RedBox(false);
            setRequest2RedBox(false);
            std::vector<HtmlString> emptyDescription;
            setOfferDescription(&emptyDescription);
            m_tradeFocusSet = true;
        }
        else
        {
            MerchantRecipe* recipe = m_trades.at(m_tradeRow + m_tradeOffset).first;

            std::wstring villagerText = L10N::GetString(IDS_VILLAGER_OFFERS_ITEM);
            villagerText = replaceAll(villagerText, std::wstring(L"{*VILLAGER_TYPE*}"),
                                      m_merchant.get()->getDisplayName());
            villagerText.replace(villagerText.find(L"%s"), 2, recipe->getSellItem().get()->getHoverName());
            setTitle(villagerText);
            std::vector<HtmlString>* description = GetItemDescription(recipe->getSellItem());
            addLevelLine(description, recipe);
            setOfferDescription(description);

            not_null_ptr<ItemInstance> buyA = recipe->getBuyAItem();
            not_null_ptr<ItemInstance> buyB = recipe->getBuyBItem();
            if (!buyA.get()->isEmpty())
            {
                setRequest1Name(buyA.get()->getHoverName());
                setRequest2Name(buyB.get()->isEmpty() ? std::wstring(L"") : buyB.get()->getHoverName());
            }
            else
            {
                setRequest1Name(std::wstring(L""));
                setRequest2Name(buyB.get()->isEmpty() ? std::wstring(L"") : buyB.get()->getHoverName());
            }

            boost::shared_ptr<Player> player = Minecraft::GetInstance()->mLocalPlayers[m_playerId];
            const int matchesA = player.get()->mInventory.get()->countMatches(buyA);
            bool haveEnoughA;
            if (matchesA < 1)
            {
                setRequest1RedBox(true);
                haveEnoughA = false;
            }
            else
            {
                setRequest1RedBox(matchesA < buyA.get()->getCount());
                haveEnoughA = buyA.get()->getCount() <= matchesA;
            }

            const int matchesB = player.get()->mInventory.get()->countMatches(buyB);
            if (matchesB < 1)
            {
                setRequest2RedBox(!buyB.get()->isEmpty());
                if (haveEnoughA && buyB.get()->isEmpty())
                    tooltipHint = IDS_TOOLTIPS_TRADE;
            }
            else
            {
                setRequest2RedBox(matchesB < buyB.get()->getCount());
                if (haveEnoughA && buyB.get()->getCount() <= matchesB)
                    tooltipHint = IDS_TOOLTIPS_TRADE;
            }
            m_tradeFocusSet = true;
        }
    }

    gConsoleUIController.SetTooltips(m_playerId, tooltipHint, IDS_TOOLTIPS_EXIT, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                                     -1, -1, -1, -1, false, false);
}

void UIScene_TradingMenu::handleReload()
{
    addSlotLists(true);
    updateDisplay();
#ifdef MINECRAFT_PC
    gConsoleUIController.TouchBoxRebuild(this);
#endif
    fuiRenderNode* root = m_movie->getRootNode();
    static_cast<FJ_TradingMenu*>(root->getFuiNode())->SetSelectorSlot(m_tradeRow);
}

void UIScene_TradingMenu::showScrollRightArrow(bool show)
{
    if (m_scrollRightShown != show)
    {
        fuiRenderNode* root = m_movie->getRootNode();
        static_cast<FJ_TradingMenu*>(root->getFuiNode())->ShowScrollRightArrow(show);
        m_scrollRightShown = show;
    }
}

void UIScene_TradingMenu::showScrollLeftArrow(bool show)
{
    if (m_scrollLeftShown != show)
    {
        fuiRenderNode* root = m_movie->getRootNode();
        static_cast<FJ_TradingMenu*>(root->getFuiNode())->ShowScrollLeftArrow(show);
        m_scrollLeftShown = show;
    }
}

void UIScene_TradingMenu::handleTick()
{
    Merchant* merchant = m_merchant.get();
    MerchantRecipeList* offers = merchant->getOffers(Minecraft::GetInstance()->mLocalPlayers[m_playerId]);

    if (offers != 0 && !m_tradeFocusSet)
        updateDisplay();

    const unsigned int tradeCount = static_cast<unsigned int>(m_trades.size());
    showScrollRightArrow(static_cast<unsigned int>(m_tradeOffset + m_barSlots) < tradeCount);
    showScrollLeftArrow(m_tradeOffset > 0);

    if (!m_merchant.get()->isAvailableToTrade())
    {
        gConsoleUIController.ShowTooltip(m_playerId, 2, false);
        gConsoleUIController.ShowTooltip(m_playerId, 1, false);
        gConsoleUIController.ShowTooltip(m_playerId, 0, false);
        gConsoleUIController.ShowTooltip(m_playerId, 7, false);
        gConsoleUIController.CloseUIScenes(m_playerId, false);
    }
}

void UIScene_TradingMenu::tick()
{
    UIScene::tick();
    handleTick();
}

void UIScene_TradingMenu::moveSelector(bool right)
{
    fuiRenderNode* root = m_movie->getRootNode();
    static_cast<FJ_TradingMenu*>(root->getFuiNode())->MoveSelector(right);
}

bool UIScene_TradingMenu::handleKeyDown(int iPad, int action, bool)
{
    Minecraft* minecraft = Minecraft::GetInstance();
    if (minecraft->mGameModes[m_playerId] != 0)
    {
        Tutorial* tutorial = minecraft->mGameModes[m_playerId]->getTutorial();
        if (tutorial != 0)
        {
            tutorial->handleUIInput(action);
            if (gConsoleUIController.IsTutorialVisible(m_playerId) && !tutorial->popupPending)
            {
                GameModeConstraints* constraints = minecraft->mGameModes[m_playerId]->getGameModeConstraints();
                if (!constraints->isInputAllowed(action))
                    return false;
            }
        }
    }

    int selectedIndex;
    switch (action)
    {
    case EControllerActions_MenuB:
        gConsoleUIController.ShowTooltip(iPad, 2, false);
        gConsoleUIController.ShowTooltip(iPad, 1, false);
        gConsoleUIController.ShowTooltip(iPad, 0, false);
        gConsoleUIController.ShowTooltip(iPad, 7, false);
        gConsoleUIController.CloseUIScenes(iPad, false);
        return true;

    case EControllerActions_MenuA:
    {
        if (m_trades.empty())
            return true;

        selectedIndex = m_tradeRow + m_tradeOffset;
        if (static_cast<unsigned int>(selectedIndex) >= m_trades.size())
            return true;

        MerchantRecipe* recipe = m_trades.at(selectedIndex).first;
        if (recipe->isDeprecated() || isLocked(recipe))
            return true;

        not_null_ptr<ItemInstance> buyA = recipe->getBuyAItem();
        not_null_ptr<ItemInstance> buyB = recipe->getBuyBItem();
        boost::shared_ptr<MultiplayerLocalPlayer> player = Minecraft::GetInstance()->mLocalPlayers[m_playerId];

        const int matchesA = player.get()->mInventory.get()->countMatches(buyA);
        const int matchesB = player.get()->mInventory.get()->countMatches(buyB);

        if (buyA.get()->isEmpty() || matchesA < buyA.get()->getCount()
            || (!buyB.get()->isEmpty() && matchesB < buyB.get()->getCount()))
            return true;

        const int originalIndex = m_trades.at(selectedIndex).second;
        m_merchant.get()->notifyTrade(recipe);

        player.get()->mInventory.get()->removeResources(buyA);
        player.get()->mInventory.get()->removeResources(buyB);

        not_null_ptr<ItemInstance> sellItemCopy = recipe->getSellItem().get()->copy();
        if (!player.get()->mInventory.get()->add(sellItemCopy))
            player.get()->Player::drop(sellItemCopy, false);

        player.get()->mPacketListener->send(
            boost::shared_ptr<Packet>(new TradeItemPacket(m_merchantMenu->m_containerId, originalIndex)));

        updateDisplay();
        return true;
    }

    case EControllerActions_MenuLeft:
        if (m_tradeRow == 0)
        {
            if (m_tradeOffset < 1)
                return true;
            --m_tradeOffset;
        }
        else
        {
            --m_tradeRow;
            moveSelector(false);
        }
        updateDisplay();
        break;

    case EControllerActions_MenuRight:
        if (m_tradeRow == m_barSlots - 1)
        {
            if (m_trades.empty())
                return true;
            if (static_cast<unsigned int>(m_tradeOffset + m_barSlots) >= m_trades.size())
                return true;
            ++m_tradeOffset;
        }
        else
        {
            ++m_tradeRow;
            moveSelector(true);
        }
        updateDisplay();
        break;

    default:
        return false;
    }

    selectedIndex = m_tradeRow + m_tradeOffset;
    if (m_trades.empty() || static_cast<unsigned int>(selectedIndex) >= m_trades.size())
        return true;

    const int originalIndex = m_trades.at(selectedIndex).second;
    m_merchantMenu->setSelectionHint(originalIndex);

    ByteArrayOutputStream byteStream;
    DataOutputStream dataStream(&byteStream);
    dataStream.writeInt(originalIndex);

    Minecraft::GetInstance()
        ->getConnection(m_playerId)
        ->send(boost::shared_ptr<Packet>(new ServerboundCustomPayloadPacket(
            ServerboundCustomPayloadPacket::TRADER_SELECTION_PACKET, byteStream.toByteArray())));

    return true;
}

void UIScene_TradingMenu::handleInput(int, int action, bool repeat, bool pressed, bool released, bool& handled)
{
    gConsoleUIController.AnimateKeyPress(m_playerId, action, repeat, pressed, released);
    if (pressed)
        handled = handleKeyDown(m_playerId, action, repeat);
}

#ifdef MINECRAFT_PC
void TradeClickArea::UpdateControl()
{
    if (m_fuiRenderNode == 0)
        return;

    screenX = 0.0f;
    screenY = 0.0f;
    for (fuiRenderNode* node = m_fuiRenderNode; node != 0; node = node->getParent())
    {
        screenX += node->getX();
        screenY += node->getY();
    }
    m_width = m_fuiRenderNode->getWidth();
    m_height = m_fuiRenderNode->getHeight();

    UIControl* panel = m_scene->GetMainPanel();
    m_x = screenX - (panel != 0 ? panel->getXPos() : 0.0f);
    m_y = screenY - (panel != 0 ? panel->getYPos() : 0.0f);
}

void UIScene_TradingMenu::handleTouchInput(unsigned int, int touchX, int, int control, bool, bool, bool released)
{
    if (!released)
        return;

    if (control == CLICK_SCROLL_LEFT || control == CLICK_SCROLL_RIGHT)
    {
        bool right = control == CLICK_SCROLL_RIGHT;
        if (right ? !m_scrollRightShown : !m_scrollLeftShown)
            return;

        int row = m_tradeRow;
        int edge = right ? m_barSlots - 1 : 0;
        int toEdge = right ? EControllerActions_MenuRight : EControllerActions_MenuLeft;
        int back = right ? EControllerActions_MenuLeft : EControllerActions_MenuRight;
        while (m_tradeRow != edge)
            handleKeyDown(m_playerId, toEdge, false);
        handleKeyDown(m_playerId, toEdge, false);
        while (m_tradeRow != row)
            handleKeyDown(m_playerId, back, false);
        return;
    }

    if (control != CLICK_TRADE_BAR || m_barSlots <= 0)
        return;

    float barLeft = tradeBarClick.screenX;
    float slotWidth = tradeBarClick.getWidth() / (float)m_barSlots;
    if (slotWidth <= 0.0f || (float)touchX < barLeft)
        return;
    int row = (int)(((float)touchX - barLeft) / slotWidth);
    if (row >= m_barSlots)
        return;

    if ((unsigned int)(row + m_tradeOffset) >= m_trades.size())
        return;

    if (row == m_tradeRow)
    {
        handleKeyDown(m_playerId, EControllerActions_MenuA, false);
        return;
    }

    while (m_tradeRow < row)
        handleKeyDown(m_playerId, EControllerActions_MenuRight, false);
    while (m_tradeRow > row)
        handleKeyDown(m_playerId, EControllerActions_MenuLeft, false);
}
#endif

void UIScene_TradingMenu::customDraw(const char* name, fuiRect* rect)
{
    Minecraft* minecraft = Minecraft::GetInstance();
    if (!minecraft->mLocalPlayers[m_playerId])
        return;
    if (minecraft->mGameModes[m_playerId] == 0)
        return;

    not_null_ptr<ItemInstance> item = ItemInstance::EMPTY;
    int slotId = -1;
    std::sscanf(name, "slot_%d", &slotId);

    if (m_ps4Menu && slotId >= 0x29)
    {
        float alpha = 1.0f;
        const unsigned int selected = static_cast<unsigned int>(m_tradeRow + m_tradeOffset);
        if (slotId == 0x29)
        {
            if (selected < m_trades.size())
                item = m_trades.at(selected).first->getSellItem();
        }
        else if (static_cast<unsigned int>(slotId - 0x2a + m_tradeOffset) < m_trades.size())
        {
            MerchantRecipe* recipe = m_trades.at(slotId - 0x2a + m_tradeOffset).first;
            item = recipe->getSellItem();
            alpha = recipe->isDeprecated() ? 0.5f : 1.0f;
        }
        if (!item.get()->isEmpty())
            customDrawSlotControlFui(rect, m_playerId, item, alpha, item.get()->getItem()->isFoil(item), true, false);
        return;
    }

    if (slotId < 0x27)
    {
        Slot* slot = m_merchantMenu->getSlot(slotId);
        item = slot->getItem();
    }
    else if (slotId < 0x29)
    {
        if (!m_trades.empty() && static_cast<unsigned int>(m_tradeRow + m_tradeOffset) < m_trades.size())
        {
            MerchantRecipe* recipe = m_trades.at(m_tradeRow + m_tradeOffset).first;
            item = (slotId != 0x28) ? recipe->getBuyAItem() : recipe->getBuyBItem();
#ifdef MINECRAFT_PC
            if (m_ps4Menu)
            {
                int baseCount = (slotId != 0x28) ? recipe->getBuyCountA() : recipe->getBuyCountB();
                int struckCount = item->getCount() < baseCount ? baseCount : 0;
                if (!item->isEmpty())
                    customDrawSlotControlFui(rect, m_playerId, item, 1.0f, item->getItem()->isFoil(item), true, false,
                                             struckCount);
                return;
            }
#endif
        }
    }
    else if (!m_trades.empty() && static_cast<unsigned int>(slotId - 0x29 + m_tradeOffset) < m_trades.size())
    {
        item = m_trades.at(slotId - 0x29 + m_tradeOffset).first->getSellItem();
    }

    if (!item.get()->isEmpty())
        customDrawSlotControlFui(rect, m_playerId, item, 1.0f, item.get()->getItem()->isFoil(item), true, false);
}

void UIScene_TradingMenu::handleInventoryUpdated(void*)
{
    updateDisplay();
}

void UIScene_TradingMenu::HandleMessage(EUIMessage message, void* data)
{
    if (message == EUIMessage_Unknown)
        handleInventoryUpdated(data);
}

boost::shared_ptr<Merchant> UIScene_TradingMenu::getMerchant()
{
    return m_merchant;
}

int UIScene_TradingMenu::getSceneType()
{
    return EUIScene_TradingMenu;
}
