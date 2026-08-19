#pragma once

namespace gfx {
namespace ui {
namespace widgets {

GFX_INLINE void Button2::OnPaint(gfx::GraphicsContext& gc) {
    Widget::OnPaint(gc);
    
    std::string text = GetText();
    auto textSize = gc.GetStringMetrics(text);

    gfx::math::Rect rcClient = GetClientRect();

    int x = (rcClient.Width() - textSize.width) / 2;
    int y = (rcClient.Height() - textSize.height) / 2;

    FrameRect(gc, rcClient, m_isHovered ? EdgeStyle::Sunken : EdgeStyle::Raised);
    // gc.DrawRectangle(rcClient.x1, rcClient.y1, rcClient.Width(), rcClient.Height(), m_isHovered);

    if (m_isHovered) {
        x++;
        y++;
    }
    gc.TextOut(x, y, text);
}

GFX_INLINE void Button2::OnMouseMove(int x, int y) {
    gfx::math::Rect rcClient = GetClientRect();

    if (m_isPressed) {
        m_isHovered = rcClient.IsPointIn(x, y);
    }

    Invalidate();
}

GFX_INLINE void Button2::OnMouseDown(int x, int y) {
    EnvBase::SetCapture(m_hwnd);
    m_isPressed = true;
    m_isHovered = true;
    Invalidate();
}

GFX_INLINE void Button2::OnMouseUp(int x, int y) {
    if (m_isPressed && m_isHovered) {

        WidgetImpl* pParent = GetParent();
        if (pParent) {
            EnvBase::SendMessage(pParent, WidgetMessage::Command, this, nullptr);
        }
    }

    m_isPressed = false;
    m_isHovered = false;

    EnvBase::ReleaseCapture();
    Invalidate();
}

} // namespace widgets
} // namespace ui
} // namespace gfx
