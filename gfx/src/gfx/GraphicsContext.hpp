#pragma once

#include <gfx/math/Math.hpp> // Using Rect, Point

namespace gfx {

class Bitmap;

class GraphicsContext {
public:
    GraphicsContext() = default;
    ~GraphicsContext() = default;

    void SelectBitmap(Bitmap& bitmap);
    void DrawDot(int x, int y);
    void DrawLine(int x1, int y1, int x2, int y2);
    void DrawRectangle(gfx::math::Rect rc, bool filled = false);
    void DrawRectangle(int x, int y, int w, int h, bool filled = false);
    void DrawBitmap(const Bitmap& bm, int x, int y);
    void DrawBitmap(const Bitmap& bm, int x, int y, int xOff, int yOff, int width, int height, int stencil = false);
    void SetOffset(math::Point offset);
    void SetOffset(int x, int y);
    void SetColor(uint32_t color);
    uint32_t GetColor() const;
    math::Point GetOffset() const;
    // New: rectangle gradient fill
    void DrawRectangleGradient(gfx::math::Rect rc, uint32_t color1, uint32_t color2, bool vertical = true);
    void DrawRectangleGradient(int x, int y, int w, int h, uint32_t color1, uint32_t color2, bool vertical = true);

private:
    Bitmap* m_bitmap{nullptr};
    math::Point m_offset{0, 0};
    uint32_t m_color = 0xFFFFFFFF;
};

} // namespace gfx

#include <gfx/GraphicsContext.inl>
