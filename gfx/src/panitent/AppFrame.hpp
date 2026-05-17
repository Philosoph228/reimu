#pragma once

#include <gfx/Bitmap.hpp>
#include <gfx/BitmapFont.hpp>
#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

namespace panitent {

class AppFrame : public gfx::ui::Widget {
public:
    AppFrame() = default;
    ~AppFrame() override = default;

    gfx::ui::WidgetImpl* Create(gfx::ui::WidgetImpl* hParent) override;
    void OnCreate() override;
    void OnCommand(void* wParam, void* lParam) override;
    void OnSize(int newWidth, int newHeight) override;
    void PreCreate(gfx::ui::WidgetCreateStruct& wcs) override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnNcMouseMove(int x, int y) override;
    void OnNcMouseDown(int x, int y) override;
    void OnNcMouseUp(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseDown(int x, int y) override;
    void OnMouseUp(int x, int y) override;

private:
    enum class Tool {
        Pencil,
        Eraser
    };

    void UpdateLayout();
    void EnsureCanvas();
    void ClearCanvas();
    void FillCanvas(uint32_t color);
    void DrawToolbar(gfx::GraphicsContext& gc);
    void DrawToolbarButton(gfx::GraphicsContext& gc, gfx::BitmapFont& font, gfx::math::Rect rc,
        const std::string& label, bool selected);
    void DrawBrushButton(gfx::GraphicsContext& gc, gfx::BitmapFont& font, int index);
    void DrawSwatch(gfx::GraphicsContext& gc, int index);
    bool HandleToolbarClick(int x, int y);
    void StartStroke(int x, int y);
    void ContinueStroke(int x, int y);
    void EndStroke(int x, int y);
    void DrawStrokeLine(gfx::math::Point from, gfx::math::Point to, uint32_t color);
    void DrawDab(int x, int y, uint32_t color);
    uint32_t GetStrokeColor() const;
    gfx::math::Point ClientToCanvas(int x, int y) const;
    bool IsCanvasPoint(int x, int y) const;
    gfx::math::Rect GetToolbarRect() const;
    gfx::math::Rect GetCanvasRect() const;
    gfx::math::Rect GetPencilRect() const;
    gfx::math::Rect GetEraserRect() const;
    gfx::math::Rect GetClearRect() const;
    gfx::math::Rect GetBrushRect(int index) const;
    gfx::math::Rect GetSwatchRect(int index) const;
    static int BrushSizeAt(int index);
    static uint32_t PaletteColorAt(int index);

    static constexpr int CANVAS_WIDTH = 512;
    static constexpr int CANVAS_HEIGHT = 320;
    static constexpr int TOOLBAR_HEIGHT = 64;
    static constexpr int CANVAS_MARGIN = 8;
    static constexpr int BRUSH_COUNT = 4;
    static constexpr int PALETTE_COUNT = 9;

    std::unique_ptr<gfx::Bitmap> m_canvas;
    Tool m_activeTool = Tool::Pencil;
    uint32_t m_activeColor = 0x000000FF;
    int m_brushSize = 3;
    bool m_isDrawing = false;
    gfx::math::Point m_lastCanvasPoint{0, 0};
};

} // namespace panitent

#include "AppFrame.inl"
