#include "game/ui/FJ_ExperienceBar.hpp"

#include <string>

#include "game/ui/FJ_FuiNodeStage.hpp"
#include "game/ui/fuiRenderNodeCodeGenRect.hpp"

FJ_ExperienceBar::FJ_ExperienceBar(fuiRenderNode* renderNode)
    : FJ_ProgressBar(renderNode),
      m_pPreviewFiller(NULL),
      m_pPreviewMask(NULL),
      m_preview(0.0f)
{
    GetBarFiller();
    FJ_ProgressBar::initFiller();
    if (m_pPreviewFiller != NULL)
    {
        fuiRect rect;
        rect.xMin = 0.0f;
        rect.yMin = 0.0f;
        rect.xMax = m_pPreviewFiller->getWidth();
        rect.yMax = m_pPreviewFiller->getHeight();
        fuiRenderNodeCodeGenRect* maskNode =
            new fuiRenderNodeCodeGenRect(getStage()->m_pRenderNode, &rect, "previewMask");
        m_pPreviewMask = new FJ_FuiNode(maskNode);
        maskNode->setFuiNode(m_pPreviewMask);
        m_pPreviewFiller->addMask(m_pPreviewMask);
        setProgress(0.0f, 0.0f);
    }
}

FJ_ExperienceBar* FJ_ExperienceBar::Create(fuiRenderNode* renderNode)
{
    return new FJ_ExperienceBar(renderNode);
}

void FJ_ExperienceBar::GetBarFiller()
{
    m_pFiller = getChildByName(std::string("ExpBarFiller"))->asMovieClip();
    m_pPreviewFiller = FJ_FuiNode::asMovieClip(getChildByName(std::string("PrevBarFiller")));
}

void FJ_ExperienceBar::setProgress(float progress, float preview)
{
    FJ_ProgressBar::setProgress(progress);
    if (m_pPreviewMask == NULL)
        return;
    m_preview = preview;
    if (m_preview > 1.0f || m_preview < 0.0f)
        m_preview = m_preview > 1.0f ? 1.0f : 0.0f;
    m_pPreviewMask->setWidth((m_fillerWidth / m_pPreviewFiller->getScaleX()) * m_preview);
}

void FJ_ExperienceBar::ShowBar(bool show)
{
    FJ_ProgressBar::ShowBar(show);
    if (m_pPreviewFiller != NULL)
        m_pPreviewFiller->setVisible(show);
}

uint32_t FJ_ExperienceBar::getType()
{
    return 0x8048;
}

void FJ_ExperienceBar::Init(const std::wstring& label)
{
    (void)label;
}
