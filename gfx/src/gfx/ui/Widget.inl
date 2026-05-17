#pragma once

#include "Widget.hpp"
#include <gfx/App.hpp>        // Using GfxAppBase
#include <gfx/BitmapFont.hpp> // Using g_fontData
#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/EnvBase.hpp> // Using EnvBase
#include <gfx/ui/WidgetImpl.hpp>
#include <gfx/ui/WidgetMap.hpp> // Using WidgetMap

namespace gfx {
namespace ui {

GFX_INLINE WidgetImpl* Widget::Create(WidgetImpl* pParent) {
    WidgetCreateStruct wcs{};
    PreCreate(wcs);

    wcs.widgetProc = &Widget::StaticWidgetProc;

    m_currentWidget = this;
    m_hwnd = EnvBase::CreateWidget(wcs.widgetProc, wcs.text, wcs.style, wcs.x, wcs.y, wcs.cx, wcs.cy, pParent);
    m_currentWidget = nullptr;
    return m_hwnd;
}

GFX_INLINE void Widget::Show(bool fVisible) {
    EnvBase::ShowWidget(m_hwnd, fVisible);
}

GFX_INLINE void Widget::SetParent(WidgetImpl* pInternalWidget) {
    EnvBase::SetParent(m_hwnd, pInternalWidget);
}

GFX_INLINE WidgetImpl* Widget::GetParent() {
    return EnvBase::GetParent(m_hwnd);
}

GFX_INLINE WidgetImpl* Widget::GetHandle() const {
    return m_hwnd;
}

GFX_INLINE void Widget::SetHandle(WidgetImpl* pInternalWidget) {
    m_hwnd = pInternalWidget;
}

GFX_INLINE void Widget::PreCreate(WidgetCreateStruct& wcs) {
    wcs.style = WidgetStyle::ClientEdge;
    wcs.text = "Sample widget";
}

GFX_INLINE void Widget::OnCreate() {}
GFX_INLINE void Widget::OnDestroy() {}
GFX_INLINE void Widget::OnCommand(void* wParam, void* lParam) {}
GFX_INLINE void Widget::OnSize(int newWidth, int newHeight) {}

// Constants tuned to emulate Windows 2000 Classic look.
static constexpr int WIN2K_OUTER_BORDER = 3;    // left/right/bottom outer frame for overlapped
static constexpr int WIN2K_CAPTION_HEIGHT = 19; // caption bar height (pixels)
static constexpr int BORDER_WIDTH = 1;          // simple single-pixel border
static constexpr int CLIENT_EDGE_THICKNESS = 2; // inner sunken client edge thickness

// Include ClientEdge in non-client area, not inside client
GFX_INLINE void Widget::OnNcCalc(gfx::math::Rect& rc) {
    gfx::math::Rect rcClientOffsets{0, 0, 0, 0};
    unsigned int style = GetStyle();

    // Start with Overlapped offsets if present
    if (style & WidgetStyle::Overlapped) {
        rcClientOffsets.x1 = WIN2K_OUTER_BORDER;
        rcClientOffsets.y1 = WIN2K_OUTER_BORDER + WIN2K_CAPTION_HEIGHT;
        rcClientOffsets.x2 = -WIN2K_OUTER_BORDER;
        rcClientOffsets.y2 = -WIN2K_OUTER_BORDER;

        // menu
        if (true) {
            rcClientOffsets.y1 += 1 + 18;
        }
    }

    // Add non-overlapped offsets (Border, ClientEdge) on top
    if (!(style & WidgetStyle::Overlapped)) {
        if (style & WidgetStyle::Border) {
            rcClientOffsets.x1 += BORDER_WIDTH;
            rcClientOffsets.y1 += BORDER_WIDTH;
            rcClientOffsets.x2 -= BORDER_WIDTH;
            rcClientOffsets.y2 -= BORDER_WIDTH;
        }
    }

    // ClientEdge applies to both overlapped and non-overlapped
    if (style & WidgetStyle::ClientEdge) {
        rcClientOffsets.x1 += CLIENT_EDGE_THICKNESS;
        rcClientOffsets.y1 += CLIENT_EDGE_THICKNESS;
        rcClientOffsets.x2 -= CLIENT_EDGE_THICKNESS;
        rcClientOffsets.y2 -= CLIENT_EDGE_THICKNESS;
    }

    rc = rcClientOffsets;
}

GFX_INLINE void Widget::OnNcPaint(gfx::GraphicsContext& gc) {
    unsigned int style = GetStyle();

    // Get widget/window rect in SCREEN coords
    gfx::math::Rect rcWindowScreen = GetWidgetRect(); // x1,y1,x2,y2 in screen coords

    // Compute client offsets (in window coordinates) via OnNcCalc
    gfx::math::Rect rcOffsets;
    OnNcCalc(rcOffsets); // x1 = left inset, y1 = top inset, x2 = right inset (neg), y2 = bottom inset (neg)

    // Compute client rect in SCREEN coords by applying offsets to rcWindowScreen.
    gfx::math::Rect rcClientScreen = rcWindowScreen;
    rcClientScreen.x1 += rcOffsets.x1;
    rcClientScreen.y1 += rcOffsets.y1;
    rcClientScreen.x2 += rcOffsets.x2;
    rcClientScreen.y2 += rcOffsets.y2;

    // Convert both to window-local (0,0 top-left) coordinates for GC drawing.
    // rcWidgetLocal is used for drawing full-window background/frame/caption.
    gfx::math::Rect rcWidgetLocal = rcWindowScreen;
    rcWidgetLocal.x2 -= rcWidgetLocal.x1;
    rcWidgetLocal.y2 -= rcWidgetLocal.y1;
    rcWidgetLocal.x1 = 0;
    rcWidgetLocal.y1 = 0;

    // rcClientLocal: translate the screen client rect into window-local coords
    gfx::math::Rect rcClientLocal = rcClientScreen;
    rcClientLocal.Translate(-rcWindowScreen.x1, -rcWindowScreen.y1);

    // ----------------------
    // Draw overlapped window first (background, raised outer frame, caption)
    // ----------------------
    if (style & WidgetStyle::Overlapped) {
        uint32_t prevColor = gc.GetColor();

        // Window background (classic pale background)
        gc.SetColor(0xD3CEC7FF); // slightly warm grey (tweak if you want exact Win2K)
        gc.DrawRectangle(rcWidgetLocal, true);
        gc.SetColor(prevColor);

        // Outer raised frame (window border look)
        FrameRect(gc, rcWidgetLocal, gfx::ui::EdgeStyle::Raised);

        // Caption area and controls: compute caption rect inside the widget
        gfx::math::Rect rcClientTemp = rcWidgetLocal;
        rcClientTemp.Inflate(-WIN2K_OUTER_BORDER, -WIN2K_OUTER_BORDER); // inside outer frame
        // caption sits above client; top of client area is caption bottom
        int captionBottom = rcClientTemp.y1 + WIN2K_CAPTION_HEIGHT;
        gfx::math::Rect rcCaption = rcWidgetLocal;
        rcCaption.x1 += WIN2K_OUTER_BORDER;
        rcCaption.x2 -= WIN2K_OUTER_BORDER;
        rcCaption.y1 = WIN2K_OUTER_BORDER;
        rcCaption.y2 = WIN2K_OUTER_BORDER + WIN2K_CAPTION_HEIGHT - 1; // inclusive style

        // Draw caption (active style: deep blue)
        gc.DrawRectangleGradient(rcCaption, 0x0A246AFF, 0xA6CAF0FF, false);

        // Close button area on the right of the caption
        gfx::math::Rect rcCloseBtn = rcCaption;
        int closeSize = rcCaption.Height(); // square button
        rcCloseBtn.x1 = rcCaption.x2 - closeSize + 1;
        rcCloseBtn.x2 = rcCaption.x2;
        rcCloseBtn.Inflate(-2, -2); // padding inside button

        gfx::math::Rect rcBtn = rcCaption;
        gfx::math::SizeI szBtn = {16, rcCaption.Height() - 4};

        rcBtn.x1 = rcBtn.x2 - szBtn.x;
        rcBtn.y2 = rcBtn.y1 + szBtn.y;
        rcBtn.Translate(-2, 2);

        gc.SetColor(0xD3CEC7FF);
        for (size_t i = 0; i < 3; ++i) {
            gc.DrawRectangle(rcBtn, true);
            gfx::ui::FrameRect(gc, rcBtn, gfx::ui::EdgeStyle::Raised);

            {
                uint32_t prevColor = gc.GetColor();
                gc.SetColor(0x000000FF);
                auto bmIcons = gfx::Bitmap::FromRawData(gfx::g_btnsData, 27, 9, gfx::Bitmap::Depth::Bpp1);
                gfx::Tilemap tilemap(&bmIcons, gfx::math::SizeI(9, 9));

                int xGlyph = rcBtn.x1 + (szBtn.x - 9) / 2;
                int yGlyph = rcBtn.y1 + (szBtn.y - 9) / 2;

                tilemap.DrawTile(gc, 2 - i, xGlyph, yGlyph, true);

                gc.SetColor(prevColor);
            }

            rcBtn.Translate(-(szBtn.x + (!i ? 2 : 0)), 0);
        }

        gc.SetColor(prevColor);

        gfx::math::SizeI szIcon = {16, 16};

        // Caption text (left side). Classic uses white text for active caption.
        {
            auto bmIcons = gfx::Bitmap::FromRawData(gfx::g_iconsData, 64, 16, gfx::Bitmap::Depth::Bpp32);
            gfx::Tilemap tilemap(&bmIcons, gfx::math::SizeI(16, 16));
            tilemap.DrawTile(gc, 0, WIN2K_OUTER_BORDER + 2, WIN2K_OUTER_BORDER + (rcCaption.Height() - 16) / 2, false);
        }

        // Caption text (left side). Classic uses white text for active caption.
        {
            auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
            gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
            std::string text = GetText(); // replace with real window title
            auto textSize = tilemap.GetStringMetrics(text);

            // place text with a small left margin and vertically centered in caption
            int tx = WIN2K_OUTER_BORDER + 2 + 16 + 2;
            int ty = rcCaption.y1 + (rcCaption.Height() - textSize.height) / 2;
            uint32_t save = gc.GetColor();
            gc.SetColor(0xFFFFFFFF);
            tilemap.DrawString(gc, text, tx, ty);
            gc.SetColor(save);
        }

        std::vector<std::string> menus = {"File", "Edit", "View", "Help"};

        auto rcMenuBar = rcCaption;
        rcMenuBar.Translate(0, rcCaption.Height() + 1);

        // gc.DrawRectangle(rcMenuBar, false);

        // Caption text (left side). Classic uses white text for active caption.
        {
            auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
            gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));

            int tx = WIN2K_OUTER_BORDER + 6;

            for (auto& menu : menus) {
                std::string text = menu; // replace with real window title
                auto textSize = tilemap.GetStringMetrics(text);
                int ty = rcMenuBar.y1 + (rcMenuBar.Height() - textSize.height) / 2;

                uint32_t save = gc.GetColor();
                gc.SetColor(0x000000FF);
                tilemap.DrawString(gc, text, tx, ty);
                gc.SetColor(save);

                tx += textSize.width + 12;
            }
        }
    }

    // Draw menu

    // ----------------------
    // Draw ClientEdge (sunken) *after* overlapped drawing so it wraps the client area
    // ----------------------
    if (style & WidgetStyle::ClientEdge) {
        gfx::math::Rect rcOuter = rcClientLocal;
        rcOuter.Inflate(CLIENT_EDGE_THICKNESS, CLIENT_EDGE_THICKNESS);

        // Don't fill the whole expanded rect — that would paint over the client.
        // Instead, draw the sunken frame (the ring) around the client.
        // Optionally draw a background in the edge area only (outer minus inner) if you need the
        // classic beveled look; otherwise FrameRect is sufficient.
        FrameRect(gc, rcOuter, gfx::ui::EdgeStyle::Sunken);
    }

    // ----------------------
    // Draw simple Border for non-overlapped windows (single pixel)
    // ----------------------
    if ((style & WidgetStyle::Border) && !(style & WidgetStyle::Overlapped)) {
        // Border sits just outside the client area; inflate client to include border visually
        gfx::math::Rect rcB = rcClientLocal;
        rcB.Inflate(BORDER_WIDTH, BORDER_WIDTH);
        gc.DrawRectangle(rcB, false);
    }

    // Done
}

GFX_INLINE void Widget::OnPaint(gfx::GraphicsContext& gc) {
    gfx::math::Rect rcClient = GetClientRect();
    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xD3CEC7FF);
    gc.DrawRectangle(rcClient, true);
    gc.SetColor(prevColor);
}

GFX_INLINE void Widget::OnNcMouseMove(int xLocal, int yLocal) {
    if (!m_isNcDragging) {
        return;
    }

    gfx::math::Rect rcWidget = GetWidgetRect();
    gfx::math::Point mouseScreenPos{rcWidget.x1 + xLocal, rcWidget.y1 + yLocal};
    int dx = mouseScreenPos.x - m_lastNcMouseScreenPos.x;
    int dy = mouseScreenPos.y - m_lastNcMouseScreenPos.y;

    if (dx == 0 && dy == 0) {
        return;
    }

    int newWidgetScreenX = rcWidget.x1 + dx;
    int newWidgetScreenY = rcWidget.y1 + dy;
    int setX = newWidgetScreenX;
    int setY = newWidgetScreenY;

    if (WidgetImpl* parent = GetParent()) {
        gfx::math::Point parentClientScreen{0, 0};
        EnvBase::ClientToScreen(parent, parentClientScreen);
        setX -= parentClientScreen.x;
        setY -= parentClientScreen.y;
    }

    SetWidgetPos(setX, setY);
    m_lastNcMouseScreenPos = mouseScreenPos;
    Invalidate();
}

GFX_INLINE void Widget::OnNcMouseUp(int xLocal, int yLocal) {
    if (!m_isNcDragging) {
        return;
    }

    m_isNcDragging = false;
    EnvBase::ReleaseCapture();
    Invalidate();
}

GFX_INLINE void Widget::OnNcMouseDown(int xLocal, int yLocal) {
    if (!(GetStyle() & WidgetStyle::Overlapped)) {
        return;
    }

    gfx::math::Rect rcWidget = GetWidgetRect();
    m_lastNcMouseScreenPos = {rcWidget.x1 + xLocal, rcWidget.y1 + yLocal};
    m_isNcDragging = EnvBase::SetCapture(m_hwnd);
    Invalidate();
}
GFX_INLINE void Widget::OnMouseMove(int xLocal, int yLocal) {}
GFX_INLINE void Widget::OnMouseUp(int xLocal, int yLocal) {}
GFX_INLINE void Widget::OnMouseDown(int xLocal, int yLocal) {}

GFX_INLINE void Widget::OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight) {}
GFX_INLINE void Widget::OnSetFocus() {}
GFX_INLINE void Widget::OnKillFocus() {}
GFX_INLINE void Widget::OnKeyDown(const KeyEvent& event) {}
GFX_INLINE void Widget::OnKeyUp(const KeyEvent& event) {}
GFX_INLINE void Widget::OnChar(const CharEvent& event) {}

GFX_INLINE void Widget::Invalidate() {
    EnvBase::InvalidateWidget(m_hwnd);
}

GFX_INLINE unsigned int Widget::GetStyle() const {
    return EnvBase::GetWidgetStyle(m_hwnd);
}

GFX_INLINE void Widget::SetStyle(unsigned int newStyle) const {
    return EnvBase::SetWidgetStyle(m_hwnd, newStyle);
}

GFX_INLINE std::string Widget::GetText() const {
    return EnvBase::GetWidgetText(m_hwnd);
}

GFX_INLINE void Widget::SetText(const std::string& text) {
    EnvBase::SetWidgetText(m_hwnd, text);
}

GFX_INLINE void Widget::SetInternal(WidgetImpl* pInternalWidget) {
    m_hwnd = pInternalWidget;
}

GFX_INLINE int Widget::StaticWidgetProc(WidgetImpl* hwnd, WidgetMessage message, void* wParam, void* lParam) {
    WidgetMap& widgetMap = WidgetMap::Instance();

    Widget* pWidget = widgetMap.GetWidget(hwnd);

    if (!pWidget) {
        pWidget = m_currentWidget;
        if (pWidget) {
            pWidget->SetInternal(hwnd);
            widgetMap.Add(hwnd, pWidget);
        }
    }

    if (pWidget) {
        return pWidget->WidgetProc(hwnd, message, wParam, lParam);
    } else {
        // Defwindowproc
    }
}

GFX_INLINE int Widget::WidgetProc(WidgetImpl* hwnd, WidgetMessage message, void* wParam, void* lParam) {

    switch (message) {
    case WidgetMessage::Create:
        OnCreate();
        return 0;

    case WidgetMessage::Destroy:
        OnDestroy();
        return 0;

    case WidgetMessage::Command:
        OnCommand(wParam, lParam);
        return 0;

    case WidgetMessage::Size: {
        int32_t newWidth = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t newHeight = static_cast<int32_t>(GfxHiWord(lParam));
        OnSize(newWidth, newHeight);
    }
        return 0;

    case WidgetMessage::NcCalc: {
        gfx::math::Rect* prcClientOffsets = reinterpret_cast<gfx::math::Rect*>(wParam);
        OnNcCalc(*prcClientOffsets);
        return 0;
    }

    case WidgetMessage::NcPaint: {
        gfx::GraphicsContext* pgc = reinterpret_cast<gfx::GraphicsContext*>(wParam);
        OnNcPaint(*pgc);
        return 0;
    }

    case WidgetMessage::Paint: {
        gfx::GraphicsContext* pgc = reinterpret_cast<gfx::GraphicsContext*>(wParam);
        OnPaint(*pgc);
        return 0;
    }

    case WidgetMessage::NcMouseMove: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnNcMouseMove(xLocal, yLocal);
        return 0;
    }

    case WidgetMessage::NcMouseDown: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnNcMouseDown(xLocal, yLocal);
        return 0;
    }

    case WidgetMessage::NcMouseUp: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnNcMouseUp(xLocal, yLocal);
        return 0;
    }

    case WidgetMessage::MouseMove: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnMouseMove(xLocal, yLocal);
        return 0;
    }

    case WidgetMessage::MouseDown: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnMouseDown(xLocal, yLocal);
        return 0;
    }

    case WidgetMessage::MouseUp: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnMouseUp(xLocal, yLocal);
        return 0;
    }

    case WidgetMessage::DisplayChange: {
        int32_t newColorDepth = reinterpret_cast<int32_t>(wParam);
        int32_t newDisplayWidth = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t newDisplayHeight = static_cast<int32_t>(GfxHiWord(lParam));
        OnDisplayChange(newColorDepth, newDisplayWidth, newDisplayHeight);
        return 0;
    }

    case WidgetMessage::SetFocus:
        OnSetFocus();
        return 0;

    case WidgetMessage::KillFocus:
        OnKillFocus();
        return 0;

    case WidgetMessage::KeyDown: {
        KeyEvent* event = reinterpret_cast<KeyEvent*>(wParam);
        if (event) {
            OnKeyDown(*event);
        }
        return 0;
    }

    case WidgetMessage::KeyUp: {
        KeyEvent* event = reinterpret_cast<KeyEvent*>(wParam);
        if (event) {
            OnKeyUp(*event);
        }
        return 0;
    }

    case WidgetMessage::Char: {
        CharEvent* event = reinterpret_cast<CharEvent*>(wParam);
        if (event) {
            OnChar(*event);
        }
        return 0;
    }
    }

    return EnvBase::DefWidgetProc(hwnd, message, wParam, lParam);
}

GFX_INLINE void Widget::SetWidgetSize(int width, int height) {
    EnvBase::SetWidgetSize(m_hwnd, width, height);
}

GFX_INLINE void Widget::SetWidgetPos(int x, int y) {
    EnvBase::SetWidgetPos(m_hwnd, x, y);
}

// Get widget screen rectangle
GFX_INLINE gfx::math::Rect Widget::GetWidgetRect() const {
    gfx::math::Rect rc;
    bool status = EnvBase::GetWidgetRect(m_hwnd, rc);
    return rc;
}

// Get widget local rectangle
GFX_INLINE gfx::math::Rect Widget::GetClientRect() const {
    gfx::math::Rect rc;
    bool status = EnvBase::GetClientRect(m_hwnd, rc);
    ASSERT(status);
    return rc;
}

GFX_INLINE Widget* Widget::m_currentWidget;

} // namespace ui
} // namespace gfx
