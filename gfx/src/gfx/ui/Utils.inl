#pragma once

namespace gfx {
namespace ui {

inline void* GfxMakeLParam(uint32_t lo, uint32_t hi) {
    uint64_t val = (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(val));
}

inline uint32_t GfxLoWord(void* w) {
    std::uintptr_t v = reinterpret_cast<std::uintptr_t>(w);
    return static_cast<uint32_t>(v & 0xFFFFFFFFu);
}

inline uint32_t GfxHiWord(void* w) {
    std::uintptr_t v = reinterpret_cast<std::uintptr_t>(w);
    return static_cast<uint32_t>((v >> 32) & 0xFFFFFFFFu);
}

inline void FrameRect(GraphicsContext& gc, gfx::math::Rect rc, EdgeStyle style) {
    uint32_t prevColor = gc.GetColor();

    switch (style) {
    case EdgeStyle::Raised:
        gc.SetColor(0xFFFFFFFF);
        gc.DrawLine(rc.x1, rc.y1, rc.x1, rc.y2 - 2);
        gc.DrawLine(rc.x1, rc.y1, rc.x2 - 2, rc.y1);

        gc.SetColor(0xD3CEC7FF);
        gc.DrawLine(rc.x2 - 2, rc.y1 + 1, rc.x1 + 1, rc.y1 + 1);
        gc.DrawLine(rc.x1 + 1, rc.y1 + 1, rc.x1 + 1, rc.y2 - 2);

        gc.SetColor(0x7F7E7EFF);
        gc.DrawLine(rc.x2 - 2, rc.y1 + 1, rc.x2 - 2, rc.y2 - 2);
        gc.DrawLine(rc.x2 - 2, rc.y2 - 2, rc.x1 + 1, rc.y2 - 2);

        gc.SetColor(0x424242FF);
        gc.DrawLine(rc.x2 - 1, rc.y1, rc.x2 - 1, rc.y2 - 1);
        gc.DrawLine(rc.x2 - 1, rc.y2 - 1, rc.x1, rc.y2 - 1);
        break;

    case EdgeStyle::Sunken:
        gc.SetColor(0x424242FF);
        gc.DrawLine(rc.x1, rc.y1, rc.x1, rc.y2 - 2);
        gc.DrawLine(rc.x1, rc.y1, rc.x2 - 2, rc.y1);

        gc.SetColor(0x7F7E7EFF);
        gc.DrawLine(rc.x2 - 2, rc.y1 + 1, rc.x1 + 1, rc.y1 + 1);
        gc.DrawLine(rc.x1 + 1, rc.y1 + 1, rc.x1 + 1, rc.y2 - 2);

        gc.SetColor(0xD3CEC7FF);
        gc.DrawLine(rc.x2 - 2, rc.y1 + 1, rc.x2 - 2, rc.y2 - 2);
        gc.DrawLine(rc.x2 - 2, rc.y2 - 2, rc.x1 + 1, rc.y2 - 2);

        gc.SetColor(0xFFFFFFFF);
        gc.DrawLine(rc.x2 - 1, rc.y1, rc.x2 - 1, rc.y2 - 1);
        gc.DrawLine(rc.x2 - 1, rc.y2 - 1, rc.x1, rc.y2 - 1);
        break;
    }

    gc.SetColor(prevColor);
}

} // namespace ui
} // namespace gfx
