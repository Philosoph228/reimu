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
    void PreCreate(gfx::ui::WidgetCreateStruct& wcs) override;
    void OnCreate() override;
    void OnSize(int newWidth, int newHeight) override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnMouseDown(int x, int y) override;
    void OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight) override;
    void OnCommand(void* wParam, void* lParam) override;

private:
    struct TaskButton final {
        gfx::ui::WidgetImpl* widget = nullptr;
        gfx::math::Rect rc{};
    };

    void MeasureTaskButtons();
    int TaskButtonHitTest(int x, int y) const;

    gfx::ui::widgets::Button2 m_startButton;
    GfxStart m_start;
    std::vector<TaskButton> m_taskButtons;
};

} // namespace gfx::shell

#include "./GfxTaskbar.inl"
