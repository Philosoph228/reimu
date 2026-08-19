#pragma once

#include <gfx/Bitmap.hpp>
#include <gfx/BitmapFont.hpp>

namespace gfx {

GFX_INLINE void GraphicsContext::SelectBitmap(Bitmap& bitmap) {
    m_bitmap = &bitmap;
}

GFX_INLINE void GraphicsContext::SetColor(uint32_t color) {
    m_color = color;
}

GFX_INLINE uint32_t GraphicsContext::GetColor() const {
    return m_color;
}

GFX_INLINE void GraphicsContext::DrawDot(int x, int y) {
    if (!m_bitmap) {
        return;
    }

    m_bitmap->SetPixel(m_offset.x + x, m_offset.y + y, m_color);
}

GFX_INLINE void GraphicsContext::DrawLine(int x1, int y1, int x2, int y2) {
    // Simple Bresenham's line algorithm
    if (!m_bitmap) {
        return;
    }
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    while (true) {
        DrawDot(x1, y1);
        if (x1 == x2 && y1 == y2)
            break;
        int err2 = err * 2;
        if (err2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (err2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

GFX_INLINE void GraphicsContext::DrawRectangle(gfx::math::Rect rc, bool filled) {
    DrawRectangle(rc.x1, rc.y1, rc.Width(), rc.Height(), filled);
}

GFX_INLINE void GraphicsContext::DrawRectangle(int x, int y, int w, int h, bool filled) {
    if (!m_bitmap)
        return;
    if (w <= 0 || h <= 0)
        return;

    int bmpW = static_cast<int>(m_bitmap->Width());
    int bmpH = static_cast<int>(m_bitmap->Height());

    // вычислим правый/нижний пиксель (включительно)
    int x2 = x + w - 1;
    int y2 = y + h - 1;

    // если область полностью вне битмапа — ничего не делаем
    if (x2 < 0 || y2 < 0 || x >= bmpW || y >= bmpH)
        return;

    if (filled) {
        // ограничим диапазон по Y, чтобы не итерировать лишние строки
        int yStart = std::max(y, 0);
        int yEnd = std::min(y2, bmpH - 1);

        // для каждой строки рисуем горизонтальную линию
        for (int yy = yStart; yy <= yEnd; ++yy) {
            int lx = std::max(x, 0);
            int rx = std::min(x2, bmpW - 1);
            // DrawLine уже делает проверку на выход за границы, но мы здесь ограничили диапазон
            DrawLine(lx, yy, rx, yy);
        }
    } else {
        // Контур: 4 стороны (с учётом того, что стороны могут пересекаться при маленьких w/h)
        int left = x;
        int top = y;
        int right = x2;
        int bottom = y2;

        // Верхняя и нижняя стороны
        if (top >= 0 && top < bmpH) {
            int lx = std::max(top >= 0 ? x : 0, 0);
            // рисуем от реального левого видимого пикселя до правого видимого
            DrawLine(std::max(left, 0), top, std::min(right, bmpW - 1), top);
        }
        if (bottom >= 0 && bottom < bmpH && bottom != top) {
            DrawLine(std::max(left, 0), bottom, std::min(right, bmpW - 1), bottom);
        }

        // Левая и правая стороны (без повторного рисования углов)
        if (left >= 0 && left < bmpW) {
            int ty = std::max(top + 1, 0);
            int by = std::min(bottom - 1, bmpH - 1);
            if (by >= ty)
                DrawLine(left, ty, left, by);
        }
        if (right >= 0 && right < bmpW && right != left) {
            int ty = std::max(top + 1, 0);
            int by = std::min(bottom - 1, bmpH - 1);
            if (by >= ty)
                DrawLine(right, ty, right, by);
        }
    }
}

GFX_INLINE void GraphicsContext::DrawBitmap(const Bitmap& bm, int x, int y) const {
    auto size = bm.GetSize();
    DrawBitmap(bm, x, y, 0, 0, size.width, size.height);
}

GFX_INLINE void GraphicsContext::DrawBitmap(const Bitmap& bm, int x, int y, int xOff, int yOff, int width, int height,
    int stencil) const {
    x += m_offset.x;
    y += m_offset.y;

    if (width <= 0 || height <= 0) {
        return;
    }

    auto size = bm.GetSize();
    int w = std::min(width, size.width);
    int h = std::min(height, size.height);

    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            uint32_t color = 0;
            uint32_t src = bm.GetPixel(i + xOff, j + yOff);

            if (stencil) {
                if ((src & 0x000000FF) != 0) {
                    m_bitmap->PaintPixel(x + i, y + j, m_color);
                }
                // else: transparent, skip
                continue; // IMPORTANT: skip the second SetPixel call
            } else {
                color = src;
            }
            m_bitmap->PaintPixel(x + i, y + j, color);
        }
    }
}

GFX_INLINE void GraphicsContext::SetOffset(math::Point offset) {
    m_offset = offset;
}

GFX_INLINE void GraphicsContext::SetOffset(int x, int y) {
    SetOffset({x, y});
}

GFX_INLINE math::Point GraphicsContext::GetOffset() const {
    return m_offset;
}

GFX_INLINE void GraphicsContext::DrawRectangleGradient(gfx::math::Rect rc, uint32_t color1, uint32_t color2,
    bool vertical) {
    DrawRectangleGradient(rc.x1, rc.y1, rc.Width(), rc.Height(), color1, color2, vertical);
}

GFX_INLINE void GraphicsContext::DrawRectangleGradient(int x, int y, int w, int h, uint32_t color1, uint32_t color2,
    bool vertical) {
    if (!m_bitmap)
        return;
    if (w <= 0 || h <= 0)
        return;

    // Apply offset
    x += m_offset.x;
    y += m_offset.y;

    int bmpW = static_cast<int>(m_bitmap->Width());
    int bmpH = static_cast<int>(m_bitmap->Height());

    // compute inclusive bounds
    int x2 = x + w - 1;
    int y2 = y + h - 1;

    // fully outside?
    if (x2 < 0 || y2 < 0 || x >= bmpW || y >= bmpH)
        return;

    // Clip drawing region to bitmap bounds
    int drawX1 = std::max(x, 0);
    int drawY1 = std::max(y, 0);
    int drawX2 = std::min(x2, bmpW - 1);
    int drawY2 = std::min(y2, bmpH - 1);

    int drawW = drawX2 - drawX1 + 1;
    int drawH = drawY2 - drawY1 + 1;

    // Extract ARGB channels from colors
    auto extract = [](uint32_t c, int& a, int& r, int& g, int& b) {
        a = (c >> 24) & 0xFF;
        r = (c >> 16) & 0xFF;
        g = (c >> 8) & 0xFF;
        b = (c) & 0xFF;
    };

    int a1, r1, g1, b1;
    int a2, r2, g2, b2;
    extract(color1, a1, r1, g1, b1);
    extract(color2, a2, r2, g2, b2);

    if (vertical) {
        // For each scanline compute interpolated color and draw horizontal span
        int denom = (h > 1) ? (h - 1) : 1;
        // We must map drawY1..drawY2 (which might be clipped) to 0..h-1
        for (int yy = drawY1; yy <= drawY2; ++yy) {
            int row = yy - y; // row in [0 .. h-1]
            if (row < 0)
                row = 0;
            if (row > h - 1)
                row = h - 1;
            int wa = (a1 * (denom - row) + a2 * row) / denom;
            int wr = (r1 * (denom - row) + r2 * row) / denom;
            int wg = (g1 * (denom - row) + g2 * row) / denom;
            int wb = (b1 * (denom - row) + b2 * row) / denom;
            uint32_t color = (static_cast<uint32_t>(wa) << 24) | (static_cast<uint32_t>(wr) << 16) |
                             (static_cast<uint32_t>(wg) << 8) | (static_cast<uint32_t>(wb));

            // draw horizontal line from drawX1..drawX2
            int lx = drawX1;
            int rx = drawX2;
            for (int xx = lx; xx <= rx; ++xx) {
                m_bitmap->SetPixel(xx, yy, color);
            }
        }
    } else {
        // horizontal gradient: compute color per column and fill vertical spans
        int denom = (w > 1) ? (w - 1) : 1;
        for (int xx = drawX1; xx <= drawX2; ++xx) {
            int col = xx - x; // col in [0 .. w-1]
            if (col < 0)
                col = 0;
            if (col > w - 1)
                col = w - 1;
            int wa = (a1 * (denom - col) + a2 * col) / denom;
            int wr = (r1 * (denom - col) + r2 * col) / denom;
            int wg = (g1 * (denom - col) + g2 * col) / denom;
            int wb = (b1 * (denom - col) + b2 * col) / denom;
            uint32_t color = (static_cast<uint32_t>(wa) << 24) | (static_cast<uint32_t>(wr) << 16) |
                             (static_cast<uint32_t>(wg) << 8) | (static_cast<uint32_t>(wb));

            int ty = drawY1;
            int by = drawY2;
            for (int yy = ty; yy <= by; ++yy) {
                m_bitmap->SetPixel(xx, yy, color);
            }
        }
    }
}

// The selected font is not owned by GraphicsContext.
// The caller must ensure that the shared font is not destroyed concurrently
// while the returned pointer is in use.
GFX_INLINE const BitmapFont* GraphicsContext::TryGetFont() {
    const BitmapFont* fontPtr = nullptr;
    if (auto f = m_font.lock()) {
        fontPtr = f.get();
    } else {
        if (!m_fallbackFont) {
            m_fallbackFont = std::make_unique<OwningBitmapFontScope>();
            m_fallbackFont->fontBitmap = std::make_unique<gfx::Bitmap>(
                gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1));
            m_fallbackFont->font =
                std::make_unique<gfx::BitmapFont>(m_fallbackFont->fontBitmap.get(), gfx::math::SizeI(5, 9));
        }

        fontPtr = m_fallbackFont->font.get();
    }

    return fontPtr;
}

GFX_INLINE void GraphicsContext::TextOut(int x, int y, const std::string& str) {
    const BitmapFont* fontPtr = TryGetFont();
    fontPtr->DrawString(*this, str, x, y);
}

GFX_INLINE math::SizeI GraphicsContext::GetStringMetrics(const std::string& str) {
    const BitmapFont* fontPtr = TryGetFont();
    return fontPtr->GetStringMetrics(str);
}

} // namespace gfx
