#pragma once

#include <gfx/ui/Widget.hpp>

namespace gfx {
namespace ui {
namespace widgets {

class Button2 : public gfx::ui::Widget {
public:
    Button2() = default;
    virtual ~Button2() override = default;

protected:
    void PreCreate(WidgetCreateStruct& wcs) override {
        wcs.style = 0;
    }
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseDown(int x, int y) override;
    void OnMouseUp(int x, int y) override;

private:
    bool m_isHovered{false};
    bool m_isPressed{false};
};

} // namespace widgets
} // namespace ui
} // namespace gfx

#include <gfx/ui/widgets/Button2.inl>
