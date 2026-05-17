#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp> // Using EnvBase
#include <gfx/ui/Utils.hpp>
#include <gfx/ui/Widget.hpp>

GFX_INLINE gfx::ui::WidgetImpl* panitent::AppFrame::Create(gfx::ui::WidgetImpl* hParent) {
    using namespace gfx::ui;

    WidgetImpl* hAppFrame = Widget::Create(hParent);

    return hAppFrame;
}

GFX_INLINE void panitent::AppFrame::OnCreate() {
    SetText("Panit.ent");
    gfx::ui::Widget::OnCreate();
    EnsureCanvas();
}

GFX_INLINE void panitent::AppFrame::OnCommand(void* wParam, void* lParam) {
    gfx::ui::Widget::OnCommand(wParam, lParam);
    Invalidate();
}

GFX_INLINE void panitent::AppFrame::OnSize(int newWidth, int newHeight) {
    gfx::ui::Widget::OnSize(newWidth, newHeight);
    UpdateLayout();
}

GFX_INLINE void panitent::AppFrame::PreCreate(gfx::ui::WidgetCreateStruct& wcs) {
    wcs.style = gfx::ui::WidgetStyle::Overlapped;
}

GFX_INLINE void panitent::AppFrame::OnPaint(gfx::GraphicsContext& gc) {
    EnsureCanvas();
    gfx::ui::Widget::OnPaint(gc);
    gfx::math::Rect rcClient = GetClientRect();

    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xBDBDBDFF);
    gc.DrawRectangle(rcClient, true);

    DrawToolbar(gc);

    gfx::math::Rect rcCanvas = GetCanvasRect();
    gfx::math::Rect rcFrame = rcCanvas;
    rcFrame.Inflate(2, 2);
    gfx::ui::FrameRect(gc, rcFrame, gfx::ui::EdgeStyle::Sunken);

    int visibleWidth = std::min(CANVAS_WIDTH, rcClient.Width() - rcCanvas.x1);
    int visibleHeight = std::min(CANVAS_HEIGHT, rcClient.Height() - rcCanvas.y1);
    if (m_canvas && visibleWidth > 0 && visibleHeight > 0) {
        gc.DrawBitmap(*m_canvas, rcCanvas.x1, rcCanvas.y1, 0, 0, visibleWidth, visibleHeight);
    }

    gc.SetColor(prevColor);
}

GFX_INLINE void panitent::AppFrame::OnNcMouseMove(int x, int y) {
    gfx::ui::Widget::OnNcMouseMove(x, y);
}

GFX_INLINE void panitent::AppFrame::OnNcMouseDown(int x, int y) {
    gfx::ui::Widget::OnNcMouseDown(x, y);
}

GFX_INLINE void panitent::AppFrame::OnNcMouseUp(int x, int y) {
    gfx::ui::Widget::OnNcMouseUp(x, y);
}

GFX_INLINE void panitent::AppFrame::OnMouseMove(int x, int y) {
    if (m_isDrawing) {
        ContinueStroke(x, y);
    }
}

GFX_INLINE void panitent::AppFrame::OnMouseDown(int x, int y) {
    if (HandleToolbarClick(x, y)) {
        return;
    }

    if (IsCanvasPoint(x, y)) {
        StartStroke(x, y);
    }
}

GFX_INLINE void panitent::AppFrame::OnMouseUp(int x, int y) {
    if (m_isDrawing) {
        EndStroke(x, y);
    }
}

GFX_INLINE void panitent::AppFrame::UpdateLayout() {
    Invalidate();
}

GFX_INLINE void panitent::AppFrame::EnsureCanvas() {
    if (m_canvas) {
        return;
    }

    m_canvas = std::make_unique<gfx::Bitmap>(CANVAS_WIDTH, CANVAS_HEIGHT);
    FillCanvas(0xFFFFFFFF);
}

GFX_INLINE void panitent::AppFrame::ClearCanvas() {
    EnsureCanvas();
    FillCanvas(0xFFFFFFFF);
    Invalidate();
}

GFX_INLINE void panitent::AppFrame::FillCanvas(uint32_t color) {
    if (!m_canvas) {
        return;
    }

    for (int y = 0; y < CANVAS_HEIGHT; ++y) {
        for (int x = 0; x < CANVAS_WIDTH; ++x) {
            m_canvas->SetPixel(x, y, color);
        }
    }
}

GFX_INLINE void panitent::AppFrame::DrawToolbar(gfx::GraphicsContext& gc) {
    uint32_t prevColor = gc.GetColor();
    gfx::math::Rect rcToolbar = GetToolbarRect();

    gc.SetColor(0xD3CEC7FF);
    gc.DrawRectangle(rcToolbar, true);
    gfx::ui::FrameRect(gc, rcToolbar, gfx::ui::EdgeStyle::Raised);

    auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
    gfx::BitmapFont font(&bitmapFont, gfx::math::SizeI(5, 9));

    DrawToolbarButton(gc, font, GetPencilRect(), "Pencil", m_activeTool == Tool::Pencil);
    DrawToolbarButton(gc, font, GetEraserRect(), "Eraser", m_activeTool == Tool::Eraser);
    DrawToolbarButton(gc, font, GetClearRect(), "Clear", false);

    for (int i = 0; i < BRUSH_COUNT; ++i) {
        DrawBrushButton(gc, font, i);
    }

    for (int i = 0; i < PALETTE_COUNT; ++i) {
        DrawSwatch(gc, i);
    }

    gfx::math::Rect rcActive = gfx::math::Rect::FromPosSize(212, 38, 34, 18);
    gc.SetColor(m_activeTool == Tool::Eraser ? 0xFFFFFFFF : m_activeColor);
    gc.DrawRectangle(rcActive, true);
    gfx::ui::FrameRect(gc, rcActive, gfx::ui::EdgeStyle::Sunken);

    gc.SetColor(prevColor);
}

GFX_INLINE void panitent::AppFrame::DrawToolbarButton(gfx::GraphicsContext& gc, gfx::BitmapFont& font,
    gfx::math::Rect rc, const std::string& label, bool selected) {
    uint32_t prevColor = gc.GetColor();

    gc.SetColor(0xD3CEC7FF);
    gc.DrawRectangle(rc, true);
    gfx::ui::FrameRect(gc, rc, selected ? gfx::ui::EdgeStyle::Sunken : gfx::ui::EdgeStyle::Raised);

    auto textSize = font.GetStringMetrics(label);
    int x = rc.x1 + (rc.Width() - textSize.width) / 2 + (selected ? 1 : 0);
    int y = rc.y1 + (rc.Height() - textSize.height) / 2 + (selected ? 1 : 0);
    gc.SetColor(0x000000FF);
    font.DrawString(gc, label, x, y);

    gc.SetColor(prevColor);
}

GFX_INLINE void panitent::AppFrame::DrawBrushButton(gfx::GraphicsContext& gc, gfx::BitmapFont& font, int index) {
    int brushSize = BrushSizeAt(index);
    gfx::math::Rect rc = GetBrushRect(index);
    std::string label = std::to_string(brushSize);
    DrawToolbarButton(gc, font, rc, label, m_brushSize == brushSize);
}

GFX_INLINE void panitent::AppFrame::DrawSwatch(gfx::GraphicsContext& gc, int index) {
    uint32_t prevColor = gc.GetColor();
    uint32_t color = PaletteColorAt(index);
    gfx::math::Rect rc = GetSwatchRect(index);
    bool selected = m_activeTool == Tool::Pencil && m_activeColor == color;

    gc.SetColor(color);
    gc.DrawRectangle(rc, true);
    gfx::ui::FrameRect(gc, rc, selected ? gfx::ui::EdgeStyle::Sunken : gfx::ui::EdgeStyle::Raised);

    gc.SetColor(prevColor);
}

GFX_INLINE bool panitent::AppFrame::HandleToolbarClick(int x, int y) {
    if (!GetToolbarRect().IsPointIn(x, y)) {
        return false;
    }

    if (GetPencilRect().IsPointIn(x, y)) {
        m_activeTool = Tool::Pencil;
        Invalidate();
        return true;
    }

    if (GetEraserRect().IsPointIn(x, y)) {
        m_activeTool = Tool::Eraser;
        Invalidate();
        return true;
    }

    if (GetClearRect().IsPointIn(x, y)) {
        ClearCanvas();
        return true;
    }

    for (int i = 0; i < BRUSH_COUNT; ++i) {
        if (GetBrushRect(i).IsPointIn(x, y)) {
            m_brushSize = BrushSizeAt(i);
            Invalidate();
            return true;
        }
    }

    for (int i = 0; i < PALETTE_COUNT; ++i) {
        if (GetSwatchRect(i).IsPointIn(x, y)) {
            m_activeTool = Tool::Pencil;
            m_activeColor = PaletteColorAt(i);
            Invalidate();
            return true;
        }
    }

    return true;
}

GFX_INLINE void panitent::AppFrame::StartStroke(int x, int y) {
    EnsureCanvas();
    m_isDrawing = true;
    m_lastCanvasPoint = ClientToCanvas(x, y);
    DrawDab(m_lastCanvasPoint.x, m_lastCanvasPoint.y, GetStrokeColor());
    gfx::ui::EnvBase::SetCapture(m_hwnd);
    Invalidate();
}

GFX_INLINE void panitent::AppFrame::ContinueStroke(int x, int y) {
    gfx::math::Point ptCanvas = ClientToCanvas(x, y);
    DrawStrokeLine(m_lastCanvasPoint, ptCanvas, GetStrokeColor());
    m_lastCanvasPoint = ptCanvas;
    Invalidate();
}

GFX_INLINE void panitent::AppFrame::EndStroke(int x, int y) {
    ContinueStroke(x, y);
    m_isDrawing = false;
    gfx::ui::EnvBase::ReleaseCapture();
}

GFX_INLINE void panitent::AppFrame::DrawStrokeLine(gfx::math::Point from, gfx::math::Point to, uint32_t color) {
    int dx = std::abs(to.x - from.x);
    int sx = from.x < to.x ? 1 : -1;
    int dy = -std::abs(to.y - from.y);
    int sy = from.y < to.y ? 1 : -1;
    int err = dx + dy;

    while (true) {
        DrawDab(from.x, from.y, color);
        if (from.x == to.x && from.y == to.y) {
            break;
        }

        int e2 = err * 2;
        if (e2 >= dy) {
            err += dy;
            from.x += sx;
        }
        if (e2 <= dx) {
            err += dx;
            from.y += sy;
        }
    }
}

GFX_INLINE void panitent::AppFrame::DrawDab(int x, int y, uint32_t color) {
    if (!m_canvas) {
        return;
    }

    int radius = m_brushSize / 2;
    for (int yy = -radius; yy <= radius; ++yy) {
        for (int xx = -radius; xx <= radius; ++xx) {
            if (radius <= 0 || (xx * xx + yy * yy) <= radius * radius) {
                m_canvas->SetPixel(x + xx, y + yy, color);
            }
        }
    }
}

GFX_INLINE uint32_t panitent::AppFrame::GetStrokeColor() const {
    return m_activeTool == Tool::Eraser ? 0xFFFFFFFF : m_activeColor;
}

GFX_INLINE gfx::math::Point panitent::AppFrame::ClientToCanvas(int x, int y) const {
    gfx::math::Rect rcCanvas = GetCanvasRect();
    return {x - rcCanvas.x1, y - rcCanvas.y1};
}

GFX_INLINE bool panitent::AppFrame::IsCanvasPoint(int x, int y) const {
    gfx::math::Rect rcCanvas = GetCanvasRect();
    return x >= rcCanvas.x1 && x < rcCanvas.x1 + CANVAS_WIDTH && y >= rcCanvas.y1 && y < rcCanvas.y1 + CANVAS_HEIGHT;
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetToolbarRect() const {
    gfx::math::Rect rcClient = GetClientRect();
    return gfx::math::Rect::FromPosSize(0, 0, rcClient.Width(), TOOLBAR_HEIGHT);
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetCanvasRect() const {
    return gfx::math::Rect::FromPosSize(CANVAS_MARGIN, TOOLBAR_HEIGHT + CANVAS_MARGIN, CANVAS_WIDTH, CANVAS_HEIGHT);
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetPencilRect() const {
    return gfx::math::Rect::FromPosSize(8, 8, 62, 24);
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetEraserRect() const {
    return gfx::math::Rect::FromPosSize(74, 8, 62, 24);
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetClearRect() const {
    return gfx::math::Rect::FromPosSize(260, 8, 58, 24);
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetBrushRect(int index) const {
    return gfx::math::Rect::FromPosSize(150 + index * 26, 8, 22, 24);
}

GFX_INLINE gfx::math::Rect panitent::AppFrame::GetSwatchRect(int index) const {
    return gfx::math::Rect::FromPosSize(8 + index * 22, 38, 18, 18);
}

GFX_INLINE int panitent::AppFrame::BrushSizeAt(int index) {
    switch (index) {
    case 0:
        return 1;
    case 1:
        return 3;
    case 2:
        return 5;
    default:
        return 9;
    }
}

GFX_INLINE uint32_t panitent::AppFrame::PaletteColorAt(int index) {
    switch (index) {
    case 0:
        return 0x000000FF;
    case 1:
        return 0xFFFFFFFF;
    case 2:
        return 0xFF0000FF;
    case 3:
        return 0x00AA00FF;
    case 4:
        return 0x0000FFFF;
    case 5:
        return 0xFFFF00FF;
    case 6:
        return 0x00FFFFFF;
    case 7:
        return 0xFF00FFFF;
    default:
        return 0x808080FF;
    }
}
