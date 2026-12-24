#ifndef GAME_UI_FJ_SLOTLIST_SLOT_HPP
#define GAME_UI_FJ_SLOTLIST_SLOT_HPP

#include "game/ui/FJ_FuiNode.hpp"

class fuiRenderNode;

class FJ_SlotList_Slot : public FJ_FuiNode
{
private:
    int m_iSlotId;
    FJ_FuiNode* m_pRedBox;
    FJ_FuiNode* m_pSlotControl;
    FJ_FuiNode* m_pHighlight;
    FJ_FuiNode* m_pCross;
    FJ_FuiNode* m_pPadlock;
    bool m_bRedBoxActive;
    bool m_bHighlightActive;
    bool m_bCrossActive;
    bool m_bPadlockActive;

    void attachCentred(FJ_FuiNode* node);

public:
    FJ_SlotList_Slot(fuiRenderNode* pRenderNode);
    virtual ~FJ_SlotList_Slot();
    void SetParams(int iWidth, bool bVisible);
    void SetSlotID(int iSlotId);
    void SetHighlightActive(bool bActive);
    void SetRedBoxActive(bool bActive);
    void SetCrossActive(bool bActive);
    void SetPadlockActive(bool bActive);
    void ShowSlot(bool bVisible);
    static FJ_SlotList_Slot* Create(fuiRenderNode* pRenderNode);
    virtual unsigned int getType();
    int getSlotId();
    bool getHighLightActive();
    bool getRedBoxActive();
    bool getCrossActive();
    bool getPadlockActive();
};

#endif
