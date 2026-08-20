#pragma once

#include "Widget.hpp"
#include <gfx/App.hpp>        // Using GfxAppBase
#include <gfx/BitmapFont.hpp> // Using g_fontData
#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/EnvBase.hpp> // Using EnvBase
#include <gfx/ui/WidgetImpl.hpp>
#include <gfx/ui/WidgetMap.hpp> // Using WidgetMap
#include <gfx/ui/Menu.hpp>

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
static constexpr int WIN2K_MENU_GAP = 1;
static constexpr int WIN2K_MENU_HEIGHT = 18;
static constexpr int WIN2K_CAPTION_BUTTON_WIDTH = 16;
static constexpr int WIN2K_CAPTION_BUTTON_GAP = 2;
static constexpr int WIN2K_RESIZE_BORDER = 5;
static constexpr int BORDER_WIDTH = 1;          // simple single-pixel border
static constexpr int CLIENT_EDGE_THICKNESS = 2; // inner sunken client edge thickness

namespace {

GFX_INLINE bool IsSizingHitTest(NcHitTest hitTest) {
    return hitTest == NcHitTest::Left || hitTest == NcHitTest::Right || hitTest == NcHitTest::Top
        || hitTest == NcHitTest::Bottom || hitTest == NcHitTest::TopLeft || hitTest == NcHitTest::TopRight
        || hitTest == NcHitTest::BottomLeft || hitTest == NcHitTest::BottomRight;
}

GFX_INLINE bool IsCaptionButtonHitTest(NcHitTest hitTest) {
    return hitTest == NcHitTest::Close || hitTest == NcHitTest::MaxButton || hitTest == NcHitTest::MinButton;
}

GFX_INLINE bool HasCaptionButton(unsigned int style, NcHitTest hitTest) {
    switch (hitTest) {
    case NcHitTest::Close:
        return (style & WidgetStyle::CloseBox) != 0;
    case NcHitTest::MaxButton:
        return (style & WidgetStyle::MaximizeBox) != 0;
    case NcHitTest::MinButton:
        return (style & WidgetStyle::MinimizeBox) != 0;
    default:
        return false;
    }
}

GFX_INLINE gfx::math::Rect MakeWidgetLocalRect(const gfx::math::Rect& rcWidgetScreen) {
    return {0, 0, rcWidgetScreen.Width(), rcWidgetScreen.Height()};
}

GFX_INLINE gfx::math::Rect MakeCaptionRect(const gfx::math::Rect& rcWidgetLocal) {
    gfx::math::Rect rcCaption = rcWidgetLocal;
    rcCaption.x1 += WIN2K_OUTER_BORDER;
    rcCaption.x2 -= WIN2K_OUTER_BORDER;
    rcCaption.y1 = WIN2K_OUTER_BORDER;
    rcCaption.y2 = WIN2K_OUTER_BORDER + WIN2K_CAPTION_HEIGHT - 1;
    return rcCaption;
}

GFX_INLINE gfx::math::Rect MakeMenuBarRect(const gfx::math::Rect& rcCaption) {
    gfx::math::Rect rcMenuBar = rcCaption;
    rcMenuBar.Translate(0, rcCaption.Height() + WIN2K_MENU_GAP);
    rcMenuBar.y2 = rcMenuBar.y1 + WIN2K_MENU_HEIGHT;
    return rcMenuBar;
}

GFX_INLINE std::vector<std::pair<NcHitTest, gfx::math::Rect>> MakeCaptionButtonRects(
    unsigned int style, const gfx::math::Rect& rcCaption) {
    std::vector<std::pair<NcHitTest, gfx::math::Rect>> buttons;
    gfx::math::Rect rcBtn = rcCaption;
    rcBtn.x1 = rcBtn.x2 - WIN2K_CAPTION_BUTTON_WIDTH;
    rcBtn.y2 = rcBtn.y1 + rcCaption.Height() - 4;
    rcBtn.Translate(-2, 2);

    constexpr NcHitTest order[] = {NcHitTest::Close, NcHitTest::MaxButton, NcHitTest::MinButton};
    for (NcHitTest hitTest : order) {
        if (HasCaptionButton(style, hitTest)) {
            buttons.emplace_back(hitTest, rcBtn);
            rcBtn.Translate(-(WIN2K_CAPTION_BUTTON_WIDTH + WIN2K_CAPTION_BUTTON_GAP), 0);
        }
    }

    return buttons;
}

GFX_INLINE int CaptionButtonTileIndex(NcHitTest hitTest) {
    switch (hitTest) {
    case NcHitTest::Close:
        return 2;
    case NcHitTest::MaxButton:
        return 1;
    case NcHitTest::MinButton:
        return 0;
    default:
        return 0;
    }
}

} // namespace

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

        rcClientOffsets.y1 += WIN2K_MENU_GAP + WIN2K_MENU_HEIGHT;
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

GFX_INLINE NcHitTest Widget::OnNcHitTest(int xWidget, int yWidget) {
    unsigned int style = GetStyle();
    if (!(style & WidgetStyle::Overlapped)) {
        return NcHitTest::Client;
    }

    gfx::math::Rect rcWidgetLocal = MakeWidgetLocalRect(GetWidgetRect());
    gfx::math::Point pt{xWidget, yWidget};

    if (!rcWidgetLocal.IsPointIn(pt)) {
        return NcHitTest::Nowhere;
    }

    if (style & WidgetStyle::Resizable) {
        const bool left = xWidget < rcWidgetLocal.x1 + WIN2K_RESIZE_BORDER;
        const bool right = xWidget >= rcWidgetLocal.x2 - WIN2K_RESIZE_BORDER;
        const bool top = yWidget < rcWidgetLocal.y1 + WIN2K_RESIZE_BORDER;
        const bool bottom = yWidget >= rcWidgetLocal.y2 - WIN2K_RESIZE_BORDER;

        if (top && left) {
            return NcHitTest::TopLeft;
        }
        if (top && right) {
            return NcHitTest::TopRight;
        }
        if (bottom && left) {
            return NcHitTest::BottomLeft;
        }
        if (bottom && right) {
            return NcHitTest::BottomRight;
        }
        if (left) {
            return NcHitTest::Left;
        }
        if (right) {
            return NcHitTest::Right;
        }
        if (top) {
            return NcHitTest::Top;
        }
        if (bottom) {
            return NcHitTest::Bottom;
        }
    }

    gfx::math::Rect rcCaption = MakeCaptionRect(rcWidgetLocal);
    for (const auto& [hitTest, rcButton] : MakeCaptionButtonRects(style, rcCaption)) {
        if (rcButton.IsPointIn(pt)) {
            return hitTest;
        }
    }

    if ((style & WidgetStyle::SysMenu) != 0) {
        gfx::math::Rect rcSysMenu{
            WIN2K_OUTER_BORDER + 2,
            rcCaption.y1,
            WIN2K_OUTER_BORDER + 2 + 16,
            rcCaption.y2,
        };
        if (rcSysMenu.IsPointIn(pt)) {
            return NcHitTest::SysMenu;
        }
    }

    if (rcCaption.IsPointIn(pt)) {
        return NcHitTest::Caption;
    }

    if (MakeMenuBarRect(rcCaption).IsPointIn(pt)) {
        return NcHitTest::Menu;
    }

    return NcHitTest::Border;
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

        gfx::math::Rect rcCaption = MakeCaptionRect(rcWidgetLocal);

        // Draw caption (active style: deep blue)
        gc.DrawRectangleGradient(rcCaption, 0x0A246AFF, 0xA6CAF0FF, false);

        gc.SetColor(0xD3CEC7FF);
        gfx::math::SizeI szBtn = {WIN2K_CAPTION_BUTTON_WIDTH, rcCaption.Height() - 4};
        for (const auto& [hitTest, rcBtn] : MakeCaptionButtonRects(style, rcCaption)) {
            gc.DrawRectangle(rcBtn, true);
            bool isPressed = m_ncAction == NcAction::Button && m_activeNcHit == hitTest && m_hotNcHit == hitTest;
            gfx::ui::FrameRect(gc, rcBtn, isPressed ? gfx::ui::EdgeStyle::Sunken : gfx::ui::EdgeStyle::Raised);

            {
                uint32_t prevColor = gc.GetColor();
                gc.SetColor(0x000000FF);
                auto bmIcons = gfx::Bitmap::FromRawData(gfx::g_btnsData, 27, 9, gfx::Bitmap::Depth::Bpp1);
                gfx::Tilemap tilemap(&bmIcons, gfx::math::SizeI(9, 9));

                int xGlyph = rcBtn.x1 + (szBtn.x - 9) / 2;
                int yGlyph = rcBtn.y1 + (szBtn.y - 9) / 2;
                if (isPressed) {
                    ++xGlyph;
                    ++yGlyph;
                }

                tilemap.DrawTile(gc, CaptionButtonTileIndex(hitTest), xGlyph, yGlyph, true);

                gc.SetColor(prevColor);
            }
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
            std::string text = GetText(); // replace with real window title
            auto textSize = gc.GetStringMetrics(text);

            // place text with a small left margin and vertically centered in caption
            int tx = WIN2K_OUTER_BORDER + 2 + 16 + 2;
            int ty = rcCaption.y1 + (rcCaption.Height() - textSize.height) / 2;
            uint32_t save = gc.GetColor();
            gc.SetColor(0xFFFFFFFF);
            gc.TextOut(tx, ty, text);
            gc.SetColor(save);
        }

        std::vector<std::string> menus = {"File", "Edit", "View", "Help"};

        auto rcMenuBar = MakeMenuBarRect(rcCaption);

        // gc.DrawRectangle(rcMenuBar, false);

        // Draw menu bar
        Menu* menu = GetMenu();
        if (menu) {
            int tx = WIN2K_OUTER_BORDER + 6;
            auto menuItems = menu->GetItems();
            for (auto& mi : menuItems) {
                if (mi.m_kind == Menu::MenuItem::Separator) {
                    uint32_t save = gc.GetColor();
                    gc.SetColor(0x888888FF);
                    gc.DrawLine(tx, rcMenuBar.y1 + 2, tx, rcMenuBar.y2 - 2);
                    ++tx;

                    gc.SetColor(0xFFFFFFFF);
                    gc.DrawLine(tx, rcMenuBar.y1 + 2, tx, rcMenuBar.y2 - 2);
                    gc.SetColor(save);
                    tx += 12;
                } else {
                    auto textSize = gc.GetStringMetrics(mi.m_label);

                    int ty = rcMenuBar.y1 + (rcMenuBar.Height() - textSize.height) / 2;

                    uint32_t save = gc.GetColor();
                    gc.SetColor(0x000000FF);
                    gc.TextOut(tx, ty, mi.m_label);
                    gc.SetColor(save);

                    tx += textSize.width + 12;
                }                    
            }
        }
    }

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

GFX_INLINE void Widget::OnNcMouseMove(const NcMouseEvent& event) {
    if (!(GetStyle() & WidgetStyle::Overlapped)) {
        return;
    }

    if (m_ncAction == NcAction::None) {
        if (m_hotNcHit != event.hitTest) {
            m_hotNcHit = event.hitTest;
            Invalidate();
        }
        return;
    }

    if (m_ncAction == NcAction::Button) {
        if (m_hotNcHit != event.hitTest) {
            m_hotNcHit = event.hitTest;
            Invalidate();
        }
        return;
    }

    const int dx = event.xScreen - m_ncStartMouseScreenPos.x;
    const int dy = event.yScreen - m_ncStartMouseScreenPos.y;
    if (dx == 0 && dy == 0) {
        return;
    }

    if (m_ncAction == NcAction::Move) {
        gfx::math::Rect rcNew = m_ncStartWidgetRect;
        rcNew.Translate(dx, dy);
        SetWidgetScreenRect(rcNew);
        Invalidate();
        return;
    }

    if (m_ncAction == NcAction::Size) {
        MinMaxInfo minMaxInfo{};
        OnGetMinMaxInfo(minMaxInfo);

        gfx::math::Rect rcNew = m_ncStartWidgetRect;
        switch (m_activeNcHit) {
        case NcHitTest::Left:
        case NcHitTest::TopLeft:
        case NcHitTest::BottomLeft:
            rcNew.x1 += dx;
            break;
        case NcHitTest::Right:
        case NcHitTest::TopRight:
        case NcHitTest::BottomRight:
            rcNew.x2 += dx;
            break;
        default:
            break;
        }

        switch (m_activeNcHit) {
        case NcHitTest::Top:
        case NcHitTest::TopLeft:
        case NcHitTest::TopRight:
            rcNew.y1 += dy;
            break;
        case NcHitTest::Bottom:
        case NcHitTest::BottomLeft:
        case NcHitTest::BottomRight:
            rcNew.y2 += dy;
            break;
        default:
            break;
        }

        if (rcNew.Width() < minMaxInfo.minTrackWidth) {
            if (m_activeNcHit == NcHitTest::Left || m_activeNcHit == NcHitTest::TopLeft
                || m_activeNcHit == NcHitTest::BottomLeft) {
                rcNew.x1 = rcNew.x2 - minMaxInfo.minTrackWidth;
            } else {
                rcNew.x2 = rcNew.x1 + minMaxInfo.minTrackWidth;
            }
        }

        if (rcNew.Height() < minMaxInfo.minTrackHeight) {
            if (m_activeNcHit == NcHitTest::Top || m_activeNcHit == NcHitTest::TopLeft
                || m_activeNcHit == NcHitTest::TopRight) {
                rcNew.y1 = rcNew.y2 - minMaxInfo.minTrackHeight;
            } else {
                rcNew.y2 = rcNew.y1 + minMaxInfo.minTrackHeight;
            }
        }

        SetWidgetScreenRect(rcNew);
        Invalidate();
    }
}

GFX_INLINE void Widget::OnNcMouseUp(const NcMouseEvent& event) {
    if (m_ncAction == NcAction::None) {
        return;
    }

    NcAction action = m_ncAction;
    NcHitTest activeHit = m_activeNcHit;
    bool hitActiveButton = action == NcAction::Button && event.hitTest == activeHit;

    ResetNcTracking();
    EnvBase::ReleaseCapture();

    if (hitActiveButton) {
        if (activeHit == NcHitTest::Close) {
            EnvBase::CloseWidget(m_hwnd);
            return;
        }
        if (activeHit == NcHitTest::MinButton) {
            EnvBase::MinimizeWidget(m_hwnd);
            return;
        }
        if (activeHit == NcHitTest::MaxButton) {
            if (EnvBase::GetWidgetWindowState(m_hwnd) == WidgetWindowState::Maximized) {
                EnvBase::RestoreWidget(m_hwnd);
            } else {
                EnvBase::MaximizeWidget(m_hwnd);
            }
            return;
        }
    }

    Invalidate();
}

GFX_INLINE void Widget::OnNcMouseDown(const NcMouseEvent& event) {
    unsigned int style = GetStyle();
    if (!(style & WidgetStyle::Overlapped)) {
        return;
    }

    if (EnvBase::GetWidgetWindowState(m_hwnd) == WidgetWindowState::Minimized) {
        return;
    }

    m_activeNcHit = event.hitTest;
    m_hotNcHit = event.hitTest;
    m_ncStartMouseScreenPos = {event.xScreen, event.yScreen};
    m_ncStartWidgetRect = GetWidgetRect();

    if (IsCaptionButtonHitTest(event.hitTest) && HasCaptionButton(style, event.hitTest)) {
        m_ncAction = NcAction::Button;
        EnvBase::SetCapture(m_hwnd, MouseCaptureMode::NonClient);
        Invalidate();
        return;
    }

    if (event.hitTest == NcHitTest::Caption && EnvBase::GetWidgetWindowState(m_hwnd) == WidgetWindowState::Normal) {
        m_ncAction = NcAction::Move;
        EnvBase::SetCapture(m_hwnd, MouseCaptureMode::NonClient);
        Invalidate();
        return;
    }

    if ((style & WidgetStyle::Resizable) && IsSizingHitTest(event.hitTest)
        && EnvBase::GetWidgetWindowState(m_hwnd) == WidgetWindowState::Normal) {
        m_ncAction = NcAction::Size;
        EnvBase::SetCapture(m_hwnd, MouseCaptureMode::NonClient);
        Invalidate();
    }
}

GFX_INLINE void Widget::OnNcMouseDoubleClick(const NcMouseEvent& event) {
    if (event.hitTest != NcHitTest::Caption || !(GetStyle() & WidgetStyle::MaximizeBox)) {
        return;
    }

    if (EnvBase::GetWidgetWindowState(m_hwnd) == WidgetWindowState::Maximized) {
        EnvBase::RestoreWidget(m_hwnd);
    } else {
        EnvBase::MaximizeWidget(m_hwnd);
    }
}
GFX_INLINE void Widget::OnMouseMove(int xLocal, int yLocal) {}
GFX_INLINE void Widget::OnMouseUp(int xLocal, int yLocal) {}
GFX_INLINE void Widget::OnMouseDown(int xLocal, int yLocal) {}
GFX_INLINE void Widget::OnMouseDoubleClick(int xLocal, int yLocal) {}

GFX_INLINE void Widget::OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight) {}
GFX_INLINE void Widget::OnSetFocus() {}
GFX_INLINE void Widget::OnKillFocus() {}
GFX_INLINE void Widget::OnKeyDown(const KeyEvent& event) {}
GFX_INLINE void Widget::OnKeyUp(const KeyEvent& event) {}
GFX_INLINE void Widget::OnChar(const CharEvent& event) {}
GFX_INLINE bool Widget::OnClose() {
    return true;
}
GFX_INLINE void Widget::OnGetMinMaxInfo(MinMaxInfo& info) {}
GFX_INLINE void Widget::OnWindowStateChanged(WidgetWindowState state) {}

GFX_INLINE void Widget::ResetNcTracking() {
    m_ncAction = NcAction::None;
    m_activeNcHit = NcHitTest::Nowhere;
    m_hotNcHit = NcHitTest::Nowhere;
    m_ncStartMouseScreenPos = {0, 0};
    m_ncStartWidgetRect = {};
}

GFX_INLINE void Widget::SetWidgetScreenRect(const math::Rect& rcScreen) {
    int setX = rcScreen.x1;
    int setY = rcScreen.y1;

    if (WidgetImpl* parent = GetParent()) {
        gfx::math::Point parentClientScreen{0, 0};
        EnvBase::ClientToScreen(parent, parentClientScreen);
        setX -= parentClientScreen.x;
        setY -= parentClientScreen.y;
    }

    SetWidgetPos(setX, setY);
    SetWidgetSize(rcScreen.Width(), rcScreen.Height());
}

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
        WidgetMap::Instance().Remove(hwnd);
        if (m_hwnd == hwnd) {
            m_hwnd = nullptr;
        }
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

    case WidgetMessage::NcHitTest: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        return static_cast<int>(OnNcHitTest(xLocal, yLocal));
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
        NcMouseEvent* event = reinterpret_cast<NcMouseEvent*>(wParam);
        if (event) {
            OnNcMouseMove(*event);
        }
        return 0;
    }

    case WidgetMessage::NcMouseDown: {
        NcMouseEvent* event = reinterpret_cast<NcMouseEvent*>(wParam);
        if (event) {
            OnNcMouseDown(*event);
        }
        return 0;
    }

    case WidgetMessage::NcMouseUp: {
        NcMouseEvent* event = reinterpret_cast<NcMouseEvent*>(wParam);
        if (event) {
            OnNcMouseUp(*event);
        }
        return 0;
    }

    case WidgetMessage::NcMouseDoubleClick: {
        NcMouseEvent* event = reinterpret_cast<NcMouseEvent*>(wParam);
        if (event) {
            OnNcMouseDoubleClick(*event);
        }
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

    case WidgetMessage::MouseDoubleClick: {
        int32_t xLocal = static_cast<int32_t>(GfxLoWord(lParam));
        int32_t yLocal = static_cast<int32_t>(GfxHiWord(lParam));
        OnMouseDoubleClick(xLocal, yLocal);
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

    case WidgetMessage::Close:
        return OnClose() ? 1 : 0;

    case WidgetMessage::GetMinMaxInfo: {
        MinMaxInfo* info = reinterpret_cast<MinMaxInfo*>(wParam);
        if (info) {
            OnGetMinMaxInfo(*info);
        }
        return 0;
    }

    case WidgetMessage::WindowStateChanged:
        OnWindowStateChanged(static_cast<WidgetWindowState>(reinterpret_cast<uintptr_t>(wParam)));
        return 0;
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

GFX_INLINE void Widget::SetMenu(std::shared_ptr<Menu> menu) {
    EnvBase::SetMenu(m_hwnd, menu);
}

GFX_INLINE Menu* Widget::GetMenu() const {
    return EnvBase::GetMenu(m_hwnd);
}

GFX_INLINE Widget* Widget::m_currentWidget;

} // namespace ui
} // namespace gfx
