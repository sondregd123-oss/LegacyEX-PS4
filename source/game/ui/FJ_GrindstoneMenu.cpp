#include "game/ui/FJ_GrindstoneMenu.hpp"

#include "game/ui/FJ_Base.hpp"
#include "game/ui/FJ_FuiNodeStage.hpp"

FJ_GrindstoneMenu::FJ_GrindstoneMenu(fuiRenderNode* renderNode) : FJ_AbstractContainerDocument(renderNode)
{
    ShowRedCross(false);
}

void FJ_GrindstoneMenu::ShowRedCross(bool show)
{
    getChildByName("MainPanel.GrindstoneCross")->setVisible(show);
}

FJ_GrindstoneMenu* FJ_GrindstoneMenu::Create(fuiRenderNode* renderNode)
{
    return new FJ_GrindstoneMenu(renderNode);
}

unsigned int FJ_GrindstoneMenu::getType()
{
    return 0x71;
}

void FJ_GrindstoneMenu::SetSafeZone(int top, int bottom, int left, int right)
{
    FJ_Document::SetSafeZone(top, bottom, left, right);
    if (getStage()->getStageHeight() != 360.0f && getStage()->getStageHeight() != 540.0f)
        return;
    setX(-right);
    setY(top);
}
