#ifndef GAME_UI_FJ_TRADINGMENU_HPP
#define GAME_UI_FJ_TRADINGMENU_HPP

#include <string>

#include "game/ui/FJ_Document.hpp"

class FJ_Event;
class FJ_FuiNode;
class fuiRenderNode;

class FJ_TradingMenu : public FJ_Document
{
public:
    FJ_TradingMenu(fuiRenderNode* renderNode);

    static FJ_Document* Create(fuiRenderNode* renderNode);
    virtual unsigned int getType();
    virtual void init(FJ_Event* event);
    virtual void SetSafeZone(int top, int bottom, int left, int right);
    void ScrollRight();
    void ScrollLeft();
    void PositionOfferDescription();
    void MoveSelector(bool right);
    void SetSelectorSlot(int slot);
    void SetOfferDescription(const std::wstring& description);
    void ShowScrollRightArrow(bool show);
    void ShowScrollLeftArrow(bool show);
    int getTotalTradingSlots();
    bool hasExperienceBar();
    void SetExperience(float experience, float preview);
    void ShowExperienceBar(bool show);
    void ShowRequest2(bool show);
    void ShowPadlock(bool show);
    void ShowRedCross(bool show);

private:
    FJ_FuiNode* m_scrollRight;
    FJ_FuiNode* m_scrollLeft;
    FJ_FuiNode* m_experienceBar;
    FJ_FuiNode* m_request1;
    FJ_FuiNode* m_request2;
    FJ_FuiNode* m_result;
    FJ_FuiNode* m_padlock;
    FJ_FuiNode* m_redCross;
    int m_slotWidth;
    int m_visibleSlots;
    int m_selectorSlot;
    int m_request1Y;
    int m_request2Y;
};

#endif
