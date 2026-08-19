#pragma once

#include <gfx/math/Math.hpp> // Using Rect, Point

namespace gfx {

class Bitmap;
class BitmapFont;

struct Region {
    static Region FromRect(math::Rect rc) {
        Region rgn{};
        rgn.UnionRect(rc);
        return rgn;
    }

    Region() = default;

    [[nodiscard]] bool IsPointIn(const math::Point pt) const {
        return std::ranges::any_of(rects, [&](const math::Rect& rc) { return rc.IsPointIn(pt); });
    }

    void ExcludeRect(math::Rect rc) {
        // TODO
    }

    void UnionRect(math::Rect rc) {
        // TODO
        rects.push_back(rc);
    }

    std::vector<math::Rect> rects;
};

class GraphicsContext final {
private:
    struct OwningBitmapFontScope {
        OwningBitmapFontScope() = default;
        std::unique_ptr<gfx::Bitmap> fontBitmap = nullptr;
        std::unique_ptr<gfx::BitmapFont> font = nullptr;
    };

public:
    GraphicsContext() = default;
    ~GraphicsContext() = default;

    void SelectBitmap(Bitmap& bitmap);
    void DrawDot(int x, int y);
    void DrawLine(int x1, int y1, int x2, int y2);
    void DrawRectangle(gfx::math::Rect rc, bool filled = false);
    void DrawRectangle(int x, int y, int w, int h, bool filled = false);
    void DrawBitmap(const Bitmap& bm, int x, int y) const;
    void DrawBitmap(const Bitmap& bm, int x, int y, int xOff, int yOff, int width, int height, int stencil = false) const;
    void SetOffset(math::Point offset);
    void SetOffset(int x, int y);
    void SetColor(uint32_t color);
    uint32_t GetColor() const;
    math::Point GetOffset() const;
    // New: rectangle gradient fill
    void DrawRectangleGradient(gfx::math::Rect rc, uint32_t color1, uint32_t color2, bool vertical = true);
    void DrawRectangleGradient(int x, int y, int w, int h, uint32_t color1, uint32_t color2, bool vertical = true);
    void TextOut(int x, int y, const std::string& str);
    math::SizeI GetStringMetrics(const std::string& str);

private:
    const BitmapFont* TryGetFont();

    Bitmap* m_bitmap{nullptr};
    math::Point m_offset{0, 0};
    uint32_t m_color = 0xFFFFFFFF;
    std::weak_ptr<gfx::BitmapFont> m_font;
    std::unique_ptr<OwningBitmapFontScope> m_fallbackFont;
};

} // namespace gfx

#include <gfx/GraphicsContext.inl>
