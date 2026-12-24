#include "game/ui/FJ_CartographyMenu.hpp"

#include "game/ui/FJ_Base.hpp"
#include "game/ui/FJ_FuiNodeStage.hpp"

FJ_CartographyMenu::FJ_CartographyMenu(fuiRenderNode* renderNode) : FJ_AbstractContainerDocument(renderNode)
{
}

void FJ_CartographyMenu::SetStatus(int status)
{
    getChildByName("MainPanel.Map_Empty")->setVisible(status == 0);
    getChildByName("MainPanel.Map_Map")->setVisible(status == 1 || status == 5);
    getChildByName("MainPanel.Map_Copy")->setVisible(status == 2);
    getChildByName("MainPanel.Map_Locked")->setVisible(status == 3);
    getChildByName("MainPanel.Map_Zoom")->setVisible(status == 4);
}

FJ_CartographyMenu* FJ_CartographyMenu::Create(fuiRenderNode* renderNode)
{
    return new FJ_CartographyMenu(renderNode);
}

unsigned int FJ_CartographyMenu::getType()
{
    return 0x72;
}

void FJ_CartographyMenu::SetSafeZone(int top, int bottom, int left, int right)
{
    FJ_Document::SetSafeZone(top, bottom, left, right);
    if (getStage()->getStageHeight() != 360.0f && getStage()->getStageHeight() != 540.0f)
        return;
    setX(-right);
    setY(top);
}
