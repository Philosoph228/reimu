#pragma once

#include "WidgetImpl.hpp"
#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/Utils.hpp> // Using GfxMakeLParam

namespace gfx {
namespace ui {

GFX_INLINE WidgetImpl::WidgetImpl()
    : m_widgetProc{}
    , m_rcWidget{}
    , m_rcClient{}
    , m_menu{} {}

// Translate this widget and all children by dx, dy
GFX_INLINE void WidgetImpl::Translate(int dx, int dy) {
    m_rcWidget.Translate(dx, dy); // move this widget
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
    int userResult = 0;
    if (m_widgetProc) {
        userResult = m_widgetProc(this, message, wParam, lParam);

        /*
        switch (message) {
            using enum WidgetMessage;

        // case NcPaint: {
        //     const auto rc = ScreenToWidget(m_rcWidget);
        //     GraphicsContext& gc = *static_cast<GraphicsContext*>(wParam);
        //     uint32_t prevColor = gc.GetColor();
        //     gc.SetColor(0x0000FFFF);
        //     gc.DrawRectangle(rc, false);
        //     gc.SetColor(prevColor);
        // } break;
        //
        // case Paint: {
        //     const auto rc = ScreenToClient(m_rcClient);
        //     GraphicsContext& gc = *static_cast<GraphicsContext*>(wParam);
        //     uint32_t prevColor = gc.GetColor();
        //     gc.SetColor(0xFF0000FF);
        //     gc.DrawRectangle(rc, false);
        //     gc.SetColor(prevColor);
        // } break;
        }
        */

        return userResult;
    }

    return DefWidgetProc(this, message, wParam, lParam);
}

GFX_INLINE int WidgetImpl::DefWidgetProc(WidgetImpl* pWidgetImpl, WidgetMessage message, void* wParam, void* lParam) {
    return 0;
}

GFX_INLINE void WidgetImpl::SetMenu(std::shared_ptr<Menu> menu) {
    m_menu = menu;
}

GFX_INLINE Menu* WidgetImpl::GetMenu() const {
    if (auto menu = m_menu.lock()) {
        return menu.get();
    }
    return nullptr;
}

GFX_INLINE void WidgetImpl::Draw(GraphicsContext& gc, Region updateRegion) {
    if (!IsVisible()) {
        return;
    }

    // Update client layout first
    RecalcClientRect();

    // Call user to draw the non-client area
    gc.SetOffset(m_rcWidget.TopLeft());
    CallMessage(WidgetMessage::NcPaint, &gc, nullptr);

    // Call user to draw the client area
    gc.SetOffset(m_rcClient.TopLeft());
    CallMessage(WidgetMessage::Paint, &gc, nullptr);

    // Request children redraw
    for (const auto& child : m_children) {
        if (child) {
            child->Draw(gc, updateRegion);
        }
    }
}

GFX_INLINE std::shared_ptr<WidgetImpl> WidgetImpl::GetParent() const {
    // Parent is weak_ptr. If parent present, return locked shared_ptr
    // in other case return nullptr, which means that widget is orphan
    if (auto p = m_parent.lock()) {
        return p;
    }

    return nullptr;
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
    std::erase(m_children, child);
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

GFX_INLINE math::Rect WidgetImpl::GetClientRect() const {
    // Strip position offset
    math::Rect rcClient = m_rcClient;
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

GFX_INLINE bool WidgetImpl::ContainsPoint(math::Point ptScreen) {
    return m_rcClient.IsPointIn(ptScreen);
}

GFX_INLINE WidgetImpl* WidgetImpl::FindMouseTarget(int xScreen, int yScreen) {
    for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
        WidgetImpl* child = it->get();
        if (!child || !child->IsVisible()) {
            continue;
        }

        if (child->ContainsPoint(xScreen, yScreen)) {
            if (WidgetImpl* target = child->FindMouseTarget(xScreen, yScreen)) {
                return target;
            }
        }
    }

    if (m_rcWidget.IsPointIn(xScreen, yScreen)) {
        return this;
    }

    return nullptr;
}

GFX_INLINE NcHitTest WidgetImpl::HitTest(int xScreen, int yScreen) {
    RecalcClientRect();

    if (!m_rcWidget.IsPointIn(xScreen, yScreen)) {
        return NcHitTest::Nowhere;
    }

    if (m_rcClient.IsPointIn(xScreen, yScreen)) {
        return NcHitTest::Client;
    }

    int xLocal = xScreen - m_rcWidget.x1;
    int yLocal = yScreen - m_rcWidget.y1;
    return static_cast<NcHitTest>(CallMessage(WidgetMessage::NcHitTest, nullptr, GfxMakeLParam(xLocal, yLocal)));
}

GFX_INLINE bool WidgetImpl::FireMouseEvent(
    InternalMouseEventType type, int xScreen, int yScreen, MouseCaptureMode captureMode, bool isCaptureDispatch) {
    // Dispatch to children first (highest Z-order)
    if (!isCaptureDispatch) {
        for (auto it = m_children.rbegin(); it != m_children.rend(); ++it) {
            WidgetImpl* child = it->get();
            if (!child || !child->IsVisible())
                continue;

            if (child->ContainsPoint(xScreen, yScreen) && child->FireMouseEvent(type, xScreen, yScreen)) {
                return true;
            }
        }
    }

    // Determine client vs non-client
    bool inClient = isCaptureDispatch ? captureMode == MouseCaptureMode::Client : m_rcClient.IsPointIn(xScreen, yScreen);
    const math::Rect& rcTarget = inClient ? m_rcClient : m_rcWidget;

    // Map event type
    auto msg = WidgetMessage::Unknown;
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
    case InternalMouseEventType::DoubleClick:
        msg = inClient ? WidgetMessage::MouseDoubleClick : WidgetMessage::NcMouseDoubleClick;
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

    void* lParam = GfxMakeLParam(xLocal, yLocal);

    if (inClient) {
        CallMessage(msg, nullptr, lParam);
    } else {
        NcMouseEvent event{xLocal, yLocal, xScreen, yScreen, HitTest(xScreen, yScreen)};
        CallMessage(msg, &event, lParam);
    }
    return true;
}

GFX_INLINE void WidgetImpl::SetSize(math::SizeI newSize) {
    m_rcWidget.x2 = m_rcWidget.x1 + newSize.x;
    m_rcWidget.y2 = m_rcWidget.y1 + newSize.y;
    RecalcClientRect();

    void* lParam = GfxMakeLParam(m_rcClient.Width(), m_rcClient.Height());
    CallMessage(WidgetMessage::Size, nullptr, lParam);
}

GFX_INLINE void WidgetImpl::RecalcClientRect() {
    CallMessage(WidgetMessage::NcCalc, &m_rcClientOffsets, nullptr);

    m_rcClient = m_rcWidget;

    m_rcClient.x1 += m_rcClientOffsets.x1;
    m_rcClient.x2 += m_rcClientOffsets.x2;
    m_rcClient.y1 += m_rcClientOffsets.y1;
    m_rcClient.y2 += m_rcClientOffsets.y2;
}

GFX_INLINE void WidgetImpl::SetPos(math::Point newPos) {
    math::SizeI size = m_rcWidget.Size();

    // Compute current parent offset
    math::Point ptParentOffset = {0, 0};
    if (auto parent = m_parent.lock()) {
        ptParentOffset.x += parent->m_rcClient.x1;
        ptParentOffset.y += parent->m_rcClient.y1;
    }

    // Compute new top-left position in absolute coordinates
    math::Point newTopLeft = ptParentOffset;
    newTopLeft.Translate(newPos.x, newPos.y);

    // Compute delta
    const int dx = newTopLeft.x - m_rcWidget.x1;
    const int dy = newTopLeft.y - m_rcWidget.y1;

    // Apply to this widget and all children
    Translate(dx, dy);

    RecalcClientRect();
}

} // namespace ui
} // namespace gfx
