#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

#include <gfx/ui/widgets/Button2.hpp>
#include <gfx/ui/widgets/Spinner2.hpp>

namespace panitent {

class AppFrame : public gfx::ui::Widget {
public:
    AppFrame() = default;
    ~AppFrame() override = default;

    gfx::ui::WidgetImpl* Create(gfx::ui::WidgetImpl* hParent) override;
    void OnCreate() override;
    void OnCommand(void* wParam, void* lParam) override;
    void OnSize(int newWidth, int newHeight) override;
    void PreCreate(gfx::ui::WidgetCreateStruct& wcs) override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnNcMouseMove(int x, int y) override;
    void OnNcMouseDown(int x, int y) override;
    void OnNcMouseUp(int x, int y) override;

    bool m_isPressed{false};
    bool m_isDragged{false};
    gfx::math::Point m_lastMousePos{0, 0};

    gfx::ui::widgets::Spinner2 m_spinner;
    gfx::ui::widgets::Button2 m_btnGo;
    gfx::ui::widgets::Button2 m_btnBack;
    gfx::ui::widgets::Button2 m_btnForward;

private:
    void UpdateLayout();
};

} // namespace panitent

#include "AppFrame.inl"
