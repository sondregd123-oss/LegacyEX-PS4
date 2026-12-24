#ifndef GAME_UI_FJ_EXPERIENCEBAR_HPP
#define GAME_UI_FJ_EXPERIENCEBAR_HPP

#include "game/ui/FJ_ProgressBar.hpp"

class fuiRenderNode;

class FJ_ExperienceBar : public FJ_ProgressBar
{
public:
    explicit FJ_ExperienceBar(fuiRenderNode* renderNode);

    virtual void GetBarFiller();
    static FJ_ExperienceBar* Create(fuiRenderNode* renderNode);
    virtual uint32_t getType();
    virtual void Init(const std::wstring& label);
    using FJ_ProgressBar::setProgress;
    void setProgress(float progress, float preview);
    void ShowBar(bool show);

private:
    FJ_FuiNode* m_pPreviewFiller;
    FJ_FuiNode* m_pPreviewMask;
    float m_preview;
};

#endif
