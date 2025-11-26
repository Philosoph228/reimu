#pragma once

#include <gfx/math/Math.hpp>
#include <gfx/ui/WidgetBase.hpp>

namespace gfx {
namespace ui {

void* GfxMakeLParam(uint32_t lo, uint32_t hi);
uint32_t GfxLoWord(void* w);
uint32_t GfxHiWord(void* w);

enum class EdgeStyle {
    Unknown,
    Raised,
    Sunken
};

void FrameRect(GraphicsContext& gc, gfx::math::Rect rc, EdgeStyle style = EdgeStyle::Raised);

} // namespace ui
} // namespace gfx

#include <gfx/ui/Utils.inl>
