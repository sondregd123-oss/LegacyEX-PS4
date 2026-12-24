#include "game/ui/FJ_SlotList_Slot.hpp"
#include "game/ui/FJ_FuiNodeStage.hpp"
#include "game/ui/FJ_Factory.hpp"
#include "game/ui/fuiRenderNodeCodeGenRect.hpp"
#include "game/ui/fui.hpp"

#include <cstdio>

#include "game/ui/fuiRenderNode.hpp"
#include "game/util/Math.hpp"

FJ_SlotList_Slot::FJ_SlotList_Slot(fuiRenderNode* pRenderNode)
    : FJ_FuiNode(pRenderNode),
      m_pCross(NULL),
      m_pPadlock(NULL),
      m_bRedBoxActive(false),
      m_bHighlightActive(false),
      m_bCrossActive(false),
      m_bPadlockActive(false)
{
    m_pRedBox = FJ_Factory::createObject("fourj.listClasses.FJ_ExlamationMark", m_pRenderNode, true, NULL);
    if (gFui->hasSymbol("FJ_Slot_Cross"))
        m_pCross = FJ_Factory::createObject("FJ_Slot_Cross", m_pRenderNode, true, NULL);
    if (gFui->hasSymbol("FJ_Slot_Padlock"))
        m_pPadlock = FJ_Factory::createObject("FJ_Slot_Padlock", m_pRenderNode, true, NULL);
    m_pSlotControl = getChildByName("IconHolder")->asMovieClip();
    m_pHighlight = getChildByName("Highlight")->asMovieClip();
    m_pHighlight->setVisible(false);
}

FJ_SlotList_Slot::~FJ_SlotList_Slot()
{
    if (m_pRedBox->getParent() != NULL)
        getParent()->removeChild(m_pRedBox, false);
    delete m_pRedBox->m_pRenderNode;
    FJ_FuiNode* extras[2] = {m_pCross, m_pPadlock};
    for (int i = 0; i < 2; ++i)
    {
        if (extras[i] == NULL)
            continue;
        if (extras[i]->getParent() != NULL)
            getParent()->removeChild(extras[i], false);
        delete extras[i]->m_pRenderNode;
    }
}

void FJ_SlotList_Slot::SetParams(int iWidth, bool bVisible)
{
    m_pSlotControl->setVisible(!bVisible);
    setWidth((float)iWidth);
    setHeight((float)iWidth);
}

void FJ_SlotList_Slot::SetSlotID(int iSlotId)
{
    m_iSlotId = iSlotId;
    int offset = Math::round(getScaleX());
    FJ_FuiNode* oldControl = m_pSlotControl->getChildByName("SlotControl")->asMovieClip();
    fuiRect rect;
    rect.xMin = (float)offset;
    rect.yMin = (float)offset;
    rect.xMax = getWidth() - (float)offset;
    rect.yMax = getHeight() - (float)offset;
    char name[64];
    std::sprintf(name, "iggy_slot_%d", iSlotId);
    fuiRenderNodeCodeGenRect* renderNode = new fuiRenderNodeCodeGenRect(getStage()->m_pRenderNode, &rect, name);
    renderNode->setAlpha(0.25f);
    m_pSlotControl->removeChild(oldControl, true);
    FJ_FuiNode* replacement = new FJ_FuiNode(renderNode);
    renderNode->setFuiNode(replacement);
    int index = getParent()->getNumChildren();
    getParent()->addChildAt(replacement, index);
}

void FJ_SlotList_Slot::SetHighlightActive(bool bActive)
{
    m_pHighlight->setVisible(bActive);
    m_bHighlightActive = bActive;
}

void FJ_SlotList_Slot::SetRedBoxActive(bool bActive)
{
    if (bActive)
    {
        SetPadlockActive(false);
        if (m_pCross != NULL)
        {
            if (m_pCross->getParent() != NULL)
                getParent()->removeChild(m_pCross, false);
            m_pCross->setVisible(false);
            m_bCrossActive = false;
        }
        if (m_pRedBox->getParent() == NULL)
        {
            FJ_FuiNode* parent = getParent();
            parent->addChild(m_pRedBox);
            m_pRedBox->setX(getX() + Math::round(getScaleX()));
            m_pRedBox->setY(getY() + Math::round(getScaleY()));
        }
    }
    else if (m_pRedBox->getParent() != NULL)
    {
        getParent()->removeChild(m_pRedBox, false);
    }
    m_pRedBox->setVisible(bActive);
    m_pSlotControl->gotoAndStop(bActive ? "SlotRed" : "SlotNormal");
    m_bRedBoxActive = bActive;
}

void FJ_SlotList_Slot::attachCentred(FJ_FuiNode* node)
{
    if (node->getParent() != NULL)
        return;
    getParent()->addChild(node);
    node->setX((getWidth() - node->getWidth()) * 0.5f + getX());
    node->setY((getHeight() - node->getHeight()) * 0.5f + getY());
}

void FJ_SlotList_Slot::SetCrossActive(bool bActive)
{
    if (m_pCross == NULL)
        return;
    if (bActive)
    {
        SetRedBoxActive(false);
        SetPadlockActive(false);
        attachCentred(m_pCross);
    }
    else if (m_pCross->getParent() != NULL)
    {
        getParent()->removeChild(m_pCross, false);
    }
    m_pCross->setVisible(bActive);
    m_bCrossActive = bActive;
}

void FJ_SlotList_Slot::SetPadlockActive(bool bActive)
{
    if (m_pPadlock == NULL)
        return;
    if (bActive)
    {
        SetRedBoxActive(false);
        if (m_pCross != NULL)
        {
            if (m_pCross->getParent() != NULL)
                getParent()->removeChild(m_pCross, false);
            m_pCross->setVisible(false);
            m_bCrossActive = false;
        }
        attachCentred(m_pPadlock);
    }
    else if (m_pPadlock->getParent() != NULL)
    {
        getParent()->removeChild(m_pPadlock, false);
    }
    m_pPadlock->setVisible(bActive);
    m_pSlotControl->gotoAndStop(bActive ? "SlotDark" : "SlotNormal");
    m_bPadlockActive = bActive;
}

void FJ_SlotList_Slot::ShowSlot(bool bVisible)
{
    setVisible(bVisible);
}

FJ_SlotList_Slot* FJ_SlotList_Slot::Create(fuiRenderNode* pRenderNode)
{
    return new FJ_SlotList_Slot(pRenderNode);
}

unsigned int FJ_SlotList_Slot::getType()
{
    return 0x5f;
}

int FJ_SlotList_Slot::getSlotId()
{
    return m_iSlotId;
}

bool FJ_SlotList_Slot::getHighLightActive()
{
    return m_bHighlightActive;
}

bool FJ_SlotList_Slot::getRedBoxActive()
{
    return m_bRedBoxActive;
}

bool FJ_SlotList_Slot::getCrossActive()
{
    return m_bCrossActive;
}

bool FJ_SlotList_Slot::getPadlockActive()
{
    return m_bPadlockActive;
}
