#ifndef GAME_UI_FJ_GRINDSTONEMENU_HPP
#define GAME_UI_FJ_GRINDSTONEMENU_HPP

#include "game/ui/FJ_AbstractContainerDocument.hpp"

class fuiRenderNode;

class FJ_GrindstoneMenu : public FJ_AbstractContainerDocument
{
public:
    explicit FJ_GrindstoneMenu(fuiRenderNode* renderNode);
    void ShowRedCross(bool show);
    static FJ_GrindstoneMenu* Create(fuiRenderNode* renderNode);
    virtual unsigned int getType();
    virtual void SetSafeZone(int top, int bottom, int left, int right);
};

#endif
