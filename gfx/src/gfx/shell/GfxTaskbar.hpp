#pragma once

#include <gfx/ui/Widget.hpp>
#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/widgets/Button2.hpp>

#include "GfxStart.hpp"

namespace gfx::shell {

class GfxTaskbar : public gfx::ui::Widget {
public:
    GfxTaskbar() = default;
    virtual ~GfxTaskbar() override = default;

protected:
    void OnCreate() override;
    void OnSize(int newWidth, int newHeight) override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight) override;
    void OnCommand(void* wParam, void* lParam) override;

    gfx::ui::widgets::Button2 m_startButton;
    GfxStart m_start;
};

} // namespace gfx::shell

#include "./GfxTaskbar.inl"
