#ifndef GAME_UI_FJ_CARTOGRAPHYMENU_HPP
#define GAME_UI_FJ_CARTOGRAPHYMENU_HPP

#include "game/ui/FJ_AbstractContainerDocument.hpp"

class fuiRenderNode;

class FJ_CartographyMenu : public FJ_AbstractContainerDocument
{
public:
    explicit FJ_CartographyMenu(fuiRenderNode* renderNode);

    void SetStatus(int status);

    static FJ_CartographyMenu* Create(fuiRenderNode* renderNode);
    virtual unsigned int getType();
    virtual void SetSafeZone(int top, int bottom, int left, int right);
};

#endif
