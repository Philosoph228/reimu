#pragma once

namespace gfx {
namespace ui {
namespace widgets {

GFX_INLINE int Spinner2::GetCount() const {
    return m_counter;
}

GFX_INLINE void Spinner2::OnPaint(gfx::GraphicsContext& gc) {
    Widget::OnPaint(gc);
    RecalcRects();

    auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);

    gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));

    std::string text = std::to_string(m_counter);
    auto textSize = tilemap.GetStringMetrics(text);

    gfx::math::Rect rcClient = GetClientRect();

    // Fill background with white
    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xFFFFFFFF);
    gc.DrawRectangle(rcClient, true);
    gc.SetColor(prevColor);

    // Draw value text
    int x = 4;
    int y = (rcClient.Height() - textSize.height) / 2;
    tilemap.DrawString(gc, text, x, y);

    gfx::math::Rect btn = rcClient;
    btn.x1 = btn.x2 - 16;

    gfx::math::Rect btn1 = btn;
    btn1.y2 -= btn1.Height() / 2;

    gfx::math::Rect btn2 = btn;
    btn2.y1 += btn2.Height() / 2;

    auto DrawCenteredText = [&](const std::string& text, const gfx::math::Rect& rect) {
        auto textSize = tilemap.GetStringMetrics(text);
        int x = (rect.Width() - textSize.width) / 2;
        int y = (rect.Height() - textSize.height) / 2;
        tilemap.DrawString(gc, text, rect.x1 + x, rect.y1 + y);
    };

    auto DrawButton = [&](const std::string& text, gfx::math::Rect rect, bool isPushed) {
        gc.SetColor(0xD3CEC7FF);
        gc.DrawRectangle(rect, true);
        gc.SetColor(prevColor);

        if (isPushed) {
            rect.Translate(1, 1);
        }
        DrawCenteredText(text, rect);
        FrameRect(gc, rect, isPushed ? EdgeStyle::Sunken : EdgeStyle::Raised);
        // gc.DrawRectangle(rect, isPushed);
    };

    DrawButton("+", m_rcBtnPlus, m_isPressed && m_active == Element::PlusButton);
    DrawButton("-", m_rcBtnMinus, m_isPressed && m_active == Element::MinusButton);
}

GFX_INLINE gfx::math::Rect Spinner2::CalcElementRect(Element el) const {
    gfx::math::Rect rc = GetClientRect();

    switch (el) {
    case Element::PlusButton: {
        gfx::math::Rect btn = rc;
        btn.x1 = btn.x2 - 16;
        btn.y2 -= btn.Height() / 2;
        return btn;
    } break;

    case Element::MinusButton: {
        gfx::math::Rect btn = rc;
        btn.x1 = btn.x2 - 16;
        btn.y1 += btn.Height() / 2;
        return btn;
    } break;
    }
}

GFX_INLINE void Spinner2::RecalcRects() {
    m_rcBtnPlus = CalcElementRect(Element::PlusButton);
    m_rcBtnMinus = CalcElementRect(Element::MinusButton);
}

GFX_INLINE void Spinner2::OnMouseMove(int x, int y) {
    // Hover test in local client coords
    gfx::math::Rect rcClient = GetClientRect();
    bool wasHovered = m_isHovered;
    m_isHovered = rcClient.IsPointIn(x, y);

    // Convert incoming client coords -> screen coords once
    gfx::math::Point screenPt = {x, y};
    EnvBase::ClientToScreen(m_hwnd, screenPt); // now in screen coords

    if (m_isDragged) {
        // dx/dy in screen coords (m_lastMousePos must also be screen coords)
        int dx = screenPt.x - m_lastMousePos.x;
        int dy = screenPt.y - m_lastMousePos.y;

        if (dx != 0 || dy != 0) {
            // Widget rect in screen coords
            gfx::math::Rect rcWidget = GetWidgetRect(); // screen coords

            // New top-left in screen coordinates
            int newWidgetScreenX = rcWidget.x1 + dx;
            int newWidgetScreenY = rcWidget.y1 + dy;

            // Convert screen top-left -> coordinates expected by SetWidgetPos
            WidgetImpl* pParent = GetParent();
            int setX = newWidgetScreenX;
            int setY = newWidgetScreenY;

            if (pParent) {
                // --- PREFERRED: convert screen to parent's client coords in one call ---
                gfx::math::Point ptForParent = {newWidgetScreenX, newWidgetScreenY};
                EnvBase::ScreenToClient(pParent, ptForParent); // parent-client coords
                setX = ptForParent.x;
                setY = ptForParent.y;
            }

            EnvBase::SetWidgetPos(m_hwnd, setX, setY);

            // remember last mouse in screen coords
            m_lastMousePos = screenPt;
        }
    }

    if (m_isDragged || (wasHovered != m_isHovered))
        Invalidate();
}

GFX_INLINE void Spinner2::OnMouseDown(int x, int y) {
    // EnvBase::SetCapture(m_hwnd);

    if (m_rcBtnPlus.IsPointIn(x, y)) {
        m_active = Element::PlusButton;
        m_counter++;
    }

    if (m_rcBtnMinus.IsPointIn(x, y)) {
        m_active = Element::MinusButton;
        m_counter--;
    }

    m_isPressed = true;
    // m_isDragged = true;

    gfx::math::Point pt = {x, y};
    EnvBase::ClientToScreen(m_hwnd, pt);
    m_lastMousePos = {pt.x, pt.y};
    Invalidate();
}

GFX_INLINE void Spinner2::OnMouseUp(int x, int y) {
    m_isPressed = false;
    m_active = Element::Unknown;
    m_isDragged = false;

    // EnvBase::ReleaseCapture();

    Invalidate();
}

} // namespace widgets
} // namespace ui
} // namespace gfx
