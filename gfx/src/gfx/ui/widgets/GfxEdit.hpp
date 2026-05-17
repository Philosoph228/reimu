#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

namespace gfx {
namespace ui {
namespace widgets {

class GfxEdit : public gfx::ui::Widget {
public:
    GfxEdit() = default;
    ~GfxEdit() override = default;

protected:
    void OnCreate() override;
    void OnPaint(gfx::GraphicsContext& gc) override;

private:
    void OnMouseDown(int x, int y) override;
};

} // namespace widgets
} // namespace ui
} // namespace gfx

#include <gfx/ui/widgets/GfxEdit.inl>
