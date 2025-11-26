#pragma once

#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/Utils.hpp> // Using GfxMakeLParam

namespace gfx {
namespace ui {

GFX_INLINE WidgetImpl::WidgetImpl()
    : m_rcWindow{}
    , m_rcClient{}
    , m_widgetProc{} {
    m_parent.reset();
}

// Translate this widget and all children by dx, dy
GFX_INLINE void WidgetImpl::Translate(int dx, int dy) {
    m_rcWindow.Translate(dx, dy); // move this widget
    RecalcClientRect();

    // RecalcClientRect();

    for (auto& child : m_children) {
        if (child) {
            child->Translate(dx, dy);
        }
    }
}

GFX_INLINE int WidgetImpl::CallMessage(WidgetMessage message, void* wParam, void* lParam) {
    // ASSERT(m_widgetProc);
    if (m_widgetProc) {
        return m_widgetProc(this, message, wParam, lParam);
    }
}

GFX_INLINE void WidgetImpl::Draw(gfx::GraphicsContext& gc) {

    gc.SetOffset(m_rcWindow.x1, m_rcWindow.y1);
    CallMessage(WidgetMessage::NcPaint, reinterpret_cast<void*>(&gc), nullptr);
    RecalcClientRect();

    gc.SetOffset(m_rcClient.x1, m_rcClient.y1);
    CallMessage(WidgetMessage::Paint, reinterpret_cast<void*>(&gc), nullptr);

    for (const auto& child : m_children) {
        child->Draw(gc);
    }
}

GFX_INLINE void WidgetImpl::SetParent(std::shared_ptr<WidgetImpl> newParent) {
    // Defensive: check if old parent exists and weak_ptr is not expired
    if (!m_parent.expired()) {
        // Remove from old parent if any
        if (auto oldParent = m_parent.lock()) {
            oldParent->RemoveChild(shared_from_this());
        }
    }

    // Update parent weak_ptr
    m_parent = newParent;

    // Add to new parent if valid
    if (newParent) {
        newParent->AddChild(shared_from_this());
    }
}

GFX_INLINE void WidgetImpl::AddChild(const std::shared_ptr<WidgetImpl>& child) {
    if (!child)
        return;

    // Avoid duplicate
    auto it = std::find(m_children.begin(), m_children.end(), child);
    if (it == m_children.end()) {
        m_children.push_back(child);
    }
}

GFX_INLINE void WidgetImpl::RemoveChild(const std::shared_ptr<WidgetImpl>& child) {
    m_children.erase(std::remove(m_children.begin(), m_children.end(), child), m_children.end());
}

GFX_INLINE void WidgetImpl::Show(bool fVisible) {
    m_fVisible = fVisible;
}

GFX_INLINE bool WidgetImpl::IsVisible() const {
    return m_fVisible;
}

GFX_INLINE void WidgetImpl::SetText(const std::string& text) {
    m_text = text;
}

GFX_INLINE std::string WidgetImpl::GetText() const {
    return m_text;
}

GFX_INLINE unsigned int WidgetImpl::GetStyle() const {
    return m_style;
}

GFX_INLINE void WidgetImpl::SetStyle(unsigned int style) {
    m_style = style;
}

GFX_INLINE gfx::math::Rect WidgetImpl::GetClientRect() const {
    // Strip position offset
    gfx::math::Rect rcClient = m_rcClient;
    rcClient.Translate(-rcClient.x1, -rcClient.y1);
    return rcClient;
}

GFX_INLINE void WidgetImpl::SetWidgetProc(WidgetProc newProc) {
    m_widgetProc = newProc;
}

GFX_INLINE WidgetProc WidgetImpl::GetWidgetProc() const {
    return m_widgetProc;
}

// Is widget rect contains point in screen coordinates
GFX_INLINE bool WidgetImpl::ContainsPoint(int xScreen, int yScreen) {
    return m_rcClient.IsPointIn(xScreen, yScreen);
}

GFX_INLINE bool WidgetImpl::ContainsPoint(gfx::math::Point ptScreen) {
    return m_rcClient.IsPointIn(ptScreen);
}

GFX_INLINE bool WidgetImpl::FireMouseEvent(InternalMouseEventType type, int xScreen, int yScreen) {
    // Dispatch to children first (highest Z-order)
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
        WidgetImpl* child = it->get();
        if (!child)
            continue;

        if (child->ContainsPoint(xScreen, yScreen) && child->FireMouseEvent(type, xScreen, yScreen)) {
            return true;
        }
    }

    // Determine client vs non-client
    bool inClient = m_rcClient.IsPointIn(xScreen, yScreen);
    const gfx::math::Rect& rcTarget = inClient ? m_rcClient : m_rcWindow;

    // Map event type
    WidgetMessage msg = WidgetMessage::Unknown;
    switch (type) {
    case InternalMouseEventType::Move:
        msg = inClient ? WidgetMessage::MouseMove : WidgetMessage::NcMouseMove;
        break;
    case InternalMouseEventType::Down:
        msg = inClient ? WidgetMessage::MouseDown : WidgetMessage::NcMouseDown;
        break;
    case InternalMouseEventType::Up:
        msg = inClient ? WidgetMessage::MouseUp : WidgetMessage::NcMouseUp;
        break;
    default:
        msg = WidgetMessage::Unknown;
        break;
    }

    if (msg == WidgetMessage::Unknown)
        return false;

    // Compute local coordinates
    int xLocal = xScreen - rcTarget.x1;
    int yLocal = yScreen - rcTarget.y1;

    void* wParam = nullptr;
    void* lParam = GfxMakeLParam(xLocal, yLocal);

    CallMessage(msg, wParam, lParam);
    return true;
}

GFX_INLINE void WidgetImpl::SetSize(gfx::math::SizeI newSize) {
    m_rcWindow.x2 = m_rcWindow.x1 + newSize.x;
    m_rcWindow.y2 = m_rcWindow.y1 + newSize.y;
    RecalcClientRect();

    void* lParam = GfxMakeLParam(m_rcClient.Width(), m_rcClient.Height());
    CallMessage(WidgetMessage::Size, lParam, nullptr);
}

GFX_INLINE void WidgetImpl::RecalcClientRect() {
    CallMessage(WidgetMessage::NcCalc, reinterpret_cast<void*>(&m_rcClientOffsets), nullptr);

    m_rcClient = m_rcWindow;

    m_rcClient.x1 += m_rcClientOffsets.x1;
    m_rcClient.x2 += m_rcClientOffsets.x2;
    m_rcClient.y1 += m_rcClientOffsets.y1;
    m_rcClient.y2 += m_rcClientOffsets.y2;
}

GFX_INLINE void WidgetImpl::SetPos(gfx::math::Point newPos) {
    gfx::math::SizeI size = m_rcWindow.Size();

    // Compute current parent offset
    gfx::math::Point ptParentOffset = {0, 0};
    if (auto parent = m_parent.lock()) {
        ptParentOffset.x += parent->m_rcClient.x1;
        ptParentOffset.y += parent->m_rcClient.y1;
    }

    // Compute new top-left position in absolute coordinates
    gfx::math::Point newTopLeft = ptParentOffset;
    newTopLeft.Translate(newPos.x, newPos.y);

    // Compute delta
    int dx = newTopLeft.x - m_rcWindow.x1;
    int dy = newTopLeft.y - m_rcWindow.y1;

    // Apply to this widget and all children
    Translate(dx, dy);

    RecalcClientRect();
}

} // namespace ui
} // namespace gfx
