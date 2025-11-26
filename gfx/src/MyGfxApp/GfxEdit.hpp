#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

class GfxEdit : public gfx::ui::Widget {
public:
    GfxEdit() = default;
    virtual ~GfxEdit() = default;

protected:
    void OnCreate() override;
    void OnPaint(gfx::GraphicsContext& gc) override;

private:
    void OnMouseDown(int x, int y) override;
};

#include "./GfxEdit.inl"
