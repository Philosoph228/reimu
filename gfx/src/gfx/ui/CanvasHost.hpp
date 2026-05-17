#pragma once

#include <gfx/math/Math.hpp>
#include <gfx/ui/WidgetBase.hpp>

namespace gfx {
namespace ui {

class CanvasHost {
public:
    virtual ~CanvasHost() = default;

    // Пометить регион как грязный (добавится в queue)
    virtual void InvalidateRegion(const gfx::math::Rect& r) = 0;

    // Запускает перерисовку (в UI-потоке) — вызывается системой
    virtual void PaintNow() = 0;
    virtual void SetMouseCursor(MouseCursor cursor) = 0;

private:
    std::mutex m_mutex;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/CanvasHost.inl>
