#pragma once

#include <gfx/math/Math.hpp>
#include <gfx/ui/Widget.hpp>

namespace gfx {
namespace ui {
namespace widgets {

class Spinner2 : public Widget {
public:
    Spinner2() = default;
    virtual ~Spinner2() override = default;

    enum Element {
        Unknown,
        PlusButton,
        MinusButton
    };

    int GetCount() const;

protected:
    void OnPaint(gfx::GraphicsContext& gc) override;
    gfx::math::Rect CalcElementRect(Element el) const;
    void RecalcRects();
    void OnMouseMove(int x, int y) override;
    void OnMouseDown(int x, int y) override;
    void OnMouseUp(int x, int y) override;

private:
    bool m_isHovered{false};
    bool m_isPressed{false};
    bool m_isDragged{false};

    Element m_active;

    gfx::math::Rect m_rcBtnPlus{};
    gfx::math::Rect m_rcBtnMinus{};

    gfx::math::Point m_lastMousePos{};

    int m_counter = 0;
};

} // namespace widgets
} // namespace ui
} // namespace gfx

#include <gfx/ui/widgets/Spinner2.inl>
