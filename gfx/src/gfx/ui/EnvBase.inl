#pragma once

#include <gfx/ui/WidgetImpl.hpp>

#include "EnvBase.hpp"
#include "gfx/App.hpp"

#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/CanvasHost.hpp>
#include <gfx/ui/WidgetBase.hpp>

namespace gfx {
namespace ui {

#ifdef _WIN32
namespace {

GFX_INLINE std::wstring Utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return {};
    }

    int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (length <= 0) {
        return {};
    }

    std::wstring wide(static_cast<size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), length);
    return wide;
}

GFX_INLINE std::string WideToUtf8(const wchar_t* text) {
    if (!text || !*text) {
        return {};
    }

    int length = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (length <= 1) {
        return {};
    }

    std::string utf8(static_cast<size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, utf8.data(), length, nullptr, nullptr);
    utf8.pop_back();
    return utf8;
}

} // namespace
#endif

GFX_INLINE void EnvBase::SetCanvasHost(CanvasHost* pCanvasHost) {
    s_pCanvasHost = pCanvasHost;
}

GFX_INLINE CanvasHost* EnvBase::GetCanvasHost() {
    return s_pCanvasHost;
}

GFX_INLINE bool EnvBase::SetCapture(WidgetImpl* pWidget, MouseCaptureMode mode) {
    if (IsWidgetValid(pWidget)) {
        auto shWidget = m_widgetRegistry.GetShared(pWidget);

        if (shWidget) {
            s_pCurrentCapture = shWidget;
            s_currentCaptureMode = mode;
            return true;
        }
    }

    return false;
}

GFX_INLINE void EnvBase::ReleaseCapture() {
    s_pCurrentCapture.reset();
    s_currentCaptureMode = MouseCaptureMode::Client;
}

GFX_INLINE void EnvBase::Draw(gfx::GraphicsContext& gc, Region updateRegion) {
    for (const auto& widget : m_topLevelWidgets) {
        if (widget && widget->IsVisible()) {
            widget->Draw(gc, updateRegion);
        }
    }
}

GFX_INLINE void EnvBase::FireMouseEvent(InternalMouseEventType type, int xScreen, int yScreen) {

    if (auto captureTarget = s_pCurrentCapture.lock()) {
        if (IsWidgetValid(captureTarget.get()) && captureTarget->IsVisible()) {
            captureTarget->FireMouseEvent(type, xScreen, yScreen, s_currentCaptureMode, true);
        } else {
            ReleaseCapture();
        }
        return;
    }

    if (type == InternalMouseEventType::Move) {
        UpdateMouseCursor(xScreen, yScreen);
    }

    std::vector<std::shared_ptr<WidgetImpl>> snapshot;
    snapshot = m_topLevelWidgets;

    for (auto it = snapshot.rbegin(); it != snapshot.rend(); ++it) {
        WidgetImpl* topLevel = it->get();

        if (!topLevel || !topLevel->IsVisible()) {
            continue;
        }

        if (!topLevel->m_rcWidget.IsPointIn({xScreen, yScreen})) {
            continue;
        }

        if (type == InternalMouseEventType::Down) {
            BringWidgetToFront(topLevel);
            if (WidgetImpl* target = topLevel->FindMouseTarget(xScreen, yScreen)) {
                SetFocus(target);
            }
        }

        topLevel->FireMouseEvent(type, xScreen, yScreen);
        return;
    }

    if (type == InternalMouseEventType::Down) {
        ClearFocus();
    }
}

GFX_INLINE bool EnvBase::FireKeyDown(KeyEvent event) {
    if (auto focusTarget = s_pCurrentFocus.lock()) {
        if (IsWidgetValid(focusTarget.get()) && focusTarget->IsVisible()) {
            SendMessage(focusTarget.get(), WidgetMessage::KeyDown, &event, nullptr);
            return true;
        }
    }

    ClearFocus();
    return false;
}

GFX_INLINE bool EnvBase::FireKeyUp(KeyEvent event) {
    if (auto focusTarget = s_pCurrentFocus.lock()) {
        if (IsWidgetValid(focusTarget.get()) && focusTarget->IsVisible()) {
            SendMessage(focusTarget.get(), WidgetMessage::KeyUp, &event, nullptr);
            return true;
        }
    }

    ClearFocus();
    return false;
}

GFX_INLINE bool EnvBase::FireChar(CharEvent event) {
    if (auto focusTarget = s_pCurrentFocus.lock()) {
        if (IsWidgetValid(focusTarget.get()) && focusTarget->IsVisible()) {
            SendMessage(focusTarget.get(), WidgetMessage::Char, &event, nullptr);
            return true;
        }
    }

    ClearFocus();
    return false;
}

GFX_INLINE void EnvBase::InsertTopLevelWidget(const std::shared_ptr<WidgetImpl>& widget) {
    if (!widget) {
        return;
    }

    m_topLevelWidgets.erase(std::remove_if(m_topLevelWidgets.begin(), m_topLevelWidgets.end(),
                                [&](const std::shared_ptr<WidgetImpl>& w) { return w.get() == widget.get(); }),
        m_topLevelWidgets.end());

    if (widget->GetStyle() & WidgetStyle::TopMost) {
        m_topLevelWidgets.push_back(widget);
        return;
    }

    auto firstTopMost = std::find_if(m_topLevelWidgets.begin(), m_topLevelWidgets.end(),
        [](const std::shared_ptr<WidgetImpl>& w) { return w && (w->GetStyle() & WidgetStyle::TopMost); });
    m_topLevelWidgets.insert(firstTopMost, widget);
}

GFX_INLINE void EnvBase::BringWidgetToFront(WidgetImpl* pInternalWidget) {
    if (!IsWidgetValid(pInternalWidget)) {
        return;
    }

    auto widget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!widget) {
        return;
    }

    InsertTopLevelWidget(widget);
    if ((widget->GetStyle() & WidgetStyle::Overlapped) && !(widget->GetStyle() & WidgetStyle::TopMost)) {
        s_pForegroundWidget = widget;
    }
    InvalidateWidget(pInternalWidget);
}

GFX_INLINE WidgetImpl* EnvBase::GetForegroundWidget() {
    if (auto foreground = s_pForegroundWidget.lock()) {
        if (IsWidgetValid(foreground.get())) {
            return foreground.get();
        }
    }

    for (auto it = m_topLevelWidgets.rbegin(); it != m_topLevelWidgets.rend(); ++it) {
        WidgetImpl* widget = it->get();
        if (widget && widget->IsVisible() && (widget->GetStyle() & WidgetStyle::Overlapped)
            && !(widget->GetStyle() & WidgetStyle::TopMost)) {
            s_pForegroundWidget = *it;
            return widget;
        }
    }

    return nullptr;
}

GFX_INLINE void EnvBase::InvalidateWidget(WidgetImpl* pInternalWidget) {
    if (s_pCanvasHost != nullptr) {
        s_pCanvasHost->PaintNow();
    }

    // TODO: Invalidate widget client rect to trigger further paint update
}

GFX_INLINE bool EnvBase::IsWidgetValid(WidgetImpl* pInternalWidget) {
    return m_widgetRegistry.IsWidget(pInternalWidget);
}

GFX_INLINE bool EnvBase::IsTopLevelWidget(WidgetImpl* pInternalWidget) {
    return std::any_of(m_topLevelWidgets.begin(), m_topLevelWidgets.end(),
        [&](const std::shared_ptr<WidgetImpl>& widget) { return widget.get() == pInternalWidget; });
}

GFX_INLINE WidgetImpl* EnvBase::CreateWidget(WidgetProc pWidgetProc, std::string text, unsigned int style, int x, int y,
    int cx, int cy, WidgetImpl* parent) {
    auto newWidget = std::make_shared<WidgetImpl>();
    m_widgetRegistry.Register(newWidget);

    newWidget->SetWidgetProc(pWidgetProc);

    newWidget->SetText(text);
    newWidget->m_style = style;

    std::shared_ptr<WidgetImpl> shParent = m_widgetRegistry.GetShared(parent);
    // If has no parent it's top-level widget
    if (!parent) {
        InsertTopLevelWidget(newWidget);
    } else {
        newWidget->SetParent(shParent);
    }

    newWidget->SetPos({x, y});
    newWidget->SetSize({cx, cy});

    newWidget->CallMessage(WidgetMessage::Create, nullptr, nullptr);

    return newWidget.get();
}

GFX_INLINE bool EnvBase::CloseWidget(WidgetImpl* pInternalWidget) {
    if (!pInternalWidget || !IsWidgetValid(pInternalWidget)) {
        return false;
    }

    if (SendMessage(pInternalWidget, WidgetMessage::Close, nullptr, nullptr) != 0) {
        DestroyWidget(pInternalWidget);
        return true;
    }

    return false;
}

GFX_INLINE void EnvBase::DestroyWidget(WidgetImpl* pInternalWidget) {
    if (!pInternalWidget || !IsWidgetValid(pInternalWidget)) {
        return;
    }

    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return;
    }

    auto children = shWidget->m_children;
    for (const auto& child : children) {
        if (child && IsWidgetValid(child.get())) {
            DestroyWidget(child.get());
        }
    }

    if (s_pCurrentCapture.lock().get() == pInternalWidget) {
        ReleaseCapture();
    }
    if (s_pCurrentFocus.lock().get() == pInternalWidget) {
        ClearFocus();
    }
    if (s_pForegroundWidget.lock().get() == pInternalWidget) {
        s_pForegroundWidget.reset();
    }

    SendMessage(pInternalWidget, WidgetMessage::Destroy, 0, 0);

    if (auto parent = shWidget->m_parent.lock()) {
        parent->RemoveChild(shWidget);
    }

    m_topLevelWidgets.erase(std::remove_if(m_topLevelWidgets.begin(), m_topLevelWidgets.end(),
        [&](const std::shared_ptr<WidgetImpl>& w) { return w.get() == pInternalWidget; }),
        m_topLevelWidgets.end());

    m_widgetRegistry.Unregister(pInternalWidget);
    InvalidateWidget(nullptr);
}

GFX_INLINE bool EnvBase::MinimizeWidget(WidgetImpl* pInternalWidget) {
    if (!pInternalWidget || !IsWidgetValid(pInternalWidget) || !IsTopLevelWidget(pInternalWidget)) {
        return false;
    }

    auto widget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!widget || widget->m_windowState == WidgetWindowState::Minimized) {
        return false;
    }

    if (widget->m_windowState == WidgetWindowState::Normal) {
        widget->m_restoreRect = widget->m_rcWidget;
    }

    if (auto capture = s_pCurrentCapture.lock()) {
        if (IsDescendantOrSelf(pInternalWidget, capture.get())) {
            ReleaseCapture();
        }
    }

    if (auto focus = s_pCurrentFocus.lock()) {
        if (IsDescendantOrSelf(pInternalWidget, focus.get())) {
            ClearFocus();
        }
    }

    if (s_pForegroundWidget.lock().get() == pInternalWidget) {
        s_pForegroundWidget.reset();
    }

    widget->m_windowState = WidgetWindowState::Minimized;
    widget->Show(false);
    NotifyWindowStateChanged(pInternalWidget);
    InvalidateWidget(pInternalWidget);
    return true;
}

GFX_INLINE bool EnvBase::MaximizeWidget(WidgetImpl* pInternalWidget) {
    if (!pInternalWidget || !IsWidgetValid(pInternalWidget) || !IsTopLevelWidget(pInternalWidget)) {
        return false;
    }

    auto widget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!widget || widget->m_windowState == WidgetWindowState::Maximized) {
        return false;
    }

    if (widget->m_windowState == WidgetWindowState::Normal) {
        widget->m_restoreRect = widget->m_rcWidget;
    }

    MinMaxInfo minMaxInfo{};
    SendMessage(pInternalWidget, WidgetMessage::GetMinMaxInfo, &minMaxInfo, nullptr);

    gfx::math::Rect rcWorkArea = GetWorkArea();
    if (rcWorkArea.Width() <= 0 || rcWorkArea.Height() <= 0) {
        rcWorkArea = widget->m_rcWidget;
    }

    int width = std::max(rcWorkArea.Width(), minMaxInfo.minTrackWidth);
    int height = std::max(rcWorkArea.Height(), minMaxInfo.minTrackHeight);

    widget->m_windowState = WidgetWindowState::Maximized;
    widget->Show(true);
    widget->SetPos({rcWorkArea.x1, rcWorkArea.y1});
    widget->SetSize({width, height});
    BringWidgetToFront(pInternalWidget);
    NotifyWindowStateChanged(pInternalWidget);
    InvalidateWidget(pInternalWidget);
    return true;
}

GFX_INLINE bool EnvBase::RestoreWidget(WidgetImpl* pInternalWidget) {
    if (!pInternalWidget || !IsWidgetValid(pInternalWidget) || !IsTopLevelWidget(pInternalWidget)) {
        return false;
    }

    auto widget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!widget || widget->m_windowState == WidgetWindowState::Normal) {
        return false;
    }

    gfx::math::Rect rcRestore = widget->m_restoreRect;
    if (rcRestore.Width() <= 0 || rcRestore.Height() <= 0) {
        rcRestore = widget->m_rcWidget;
    }

    widget->m_windowState = WidgetWindowState::Normal;
    widget->Show(true);
    widget->SetPos({rcRestore.x1, rcRestore.y1});
    widget->SetSize(rcRestore.Size());
    BringWidgetToFront(pInternalWidget);
    NotifyWindowStateChanged(pInternalWidget);
    InvalidateWidget(pInternalWidget);
    return true;
}

GFX_INLINE WidgetWindowState EnvBase::GetWidgetWindowState(WidgetImpl* pInternalWidget) {
    auto widget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!widget) {
        return WidgetWindowState::Normal;
    }

    return widget->m_windowState;
}

GFX_INLINE void EnvBase::SetWorkArea(const gfx::math::Rect& rcWorkArea) {
    s_workArea = rcWorkArea;

    for (const auto& widget : m_topLevelWidgets) {
        if (!widget || widget->m_windowState != WidgetWindowState::Maximized) {
            continue;
        }

        widget->SetPos({s_workArea.x1, s_workArea.y1});
        widget->SetSize(s_workArea.Size());
    }

    InvalidateWidget(nullptr);
}

GFX_INLINE gfx::math::Rect EnvBase::GetWorkArea() {
    return s_workArea;
}

GFX_INLINE int EnvBase::DefWidgetProc(WidgetImpl* pInternalWidget, WidgetMessage message, void* wParam, void* lParam) {
    return 0;
}

GFX_INLINE int EnvBase::SendMessage(WidgetImpl* pInternalWidget, WidgetMessage message, void* wParam, void* lParam) {
    if (!IsWidgetValid(pInternalWidget)) {
        ASSERT(FALSE);
        return 0;
    }

    WidgetProc proc = pInternalWidget->GetWidgetProc();
    ASSERT(proc);
    if (!proc) {
        return 0;
    }

    return proc(pInternalWidget, message, wParam, lParam);
}

GFX_INLINE void EnvBase::ShowWidget(WidgetImpl* pInternalWidget, bool fVisible) {
    if (!IsWidgetValid(pInternalWidget)) {
        return;
    }

    pInternalWidget->Show(fVisible);
}

GFX_INLINE WidgetImpl* EnvBase::GetParent(WidgetImpl* pInternalWidget) {
    if (IsWidgetValid(pInternalWidget)) {
        std::shared_ptr<WidgetImpl> shWidget = m_widgetRegistry.GetShared(pInternalWidget);

        std::shared_ptr<WidgetImpl> parent = shWidget->m_parent.lock();
        return parent.get();
    }
}

GFX_INLINE void EnvBase::SetParent(WidgetImpl* pInternalWidget, WidgetImpl* pParent) {
    // 1) validate child
    if (!IsWidgetValid(pInternalWidget)) {
        return;
    }

    // obtain owning shared_ptr for the widget
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget)
        return; // defensive: should not happen if IsWidgetValid passed

    // helper to remove shWidget from top-level container (if present)
    auto remove_from_top_levels = [&]() {
        m_topLevelWidgets.erase(std::remove_if(m_topLevelWidgets.begin(), m_topLevelWidgets.end(),
                                    [&](const std::shared_ptr<WidgetImpl>& w) { return w.get() == shWidget.get(); }),
            m_topLevelWidgets.end());
    };

    // 2) parent == nullptr => make top-level
    if (pParent == nullptr) {
        // detach from any old parent and mark as top-level
        shWidget->SetParent(nullptr);

        InsertTopLevelWidget(shWidget);
        return;
    }

    // 3) parent != nullptr -> must be valid
    if (!IsWidgetValid(pParent)) {
        // parent pointer is invalid: treat as top-level (or choose to error/ignore)
        shWidget->SetParent(nullptr);
        InsertTopLevelWidget(shWidget);
        return;
    }

    // 4) parent is valid: get shared_ptr and set parent
    auto shParent = m_widgetRegistry.GetShared(pParent);
    if (!shParent) {
        // defensive fallback: treat as top-level
        shWidget->SetParent(nullptr);
        InsertTopLevelWidget(shWidget);
        return;
    }

    // Set parent (this should add the widget to parent's children internally)
    shWidget->SetParent(shParent);

    // remove from top-level widgets if it was there
    remove_from_top_levels();
}

GFX_INLINE bool EnvBase::GetWidgetRect(WidgetImpl* pInternalWidget, gfx::math::Rect& rc) {
    if (!IsWidgetValid(pInternalWidget)) {
        return false;
    }

    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    rc = shWidget->m_rcWidget;
    return true;
}

GFX_INLINE bool EnvBase::GetClientRect(WidgetImpl* pInternalWidget, gfx::math::Rect& rc) {
    if (!IsWidgetValid(pInternalWidget)) {
        return false;
    }

    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    rc = shWidget->GetClientRect();
    return true;
}

// Set widget position relative to it's parent
GFX_INLINE void EnvBase::SetWidgetPos(WidgetImpl* pInternalWidget, int x, int y) {
    if (!IsWidgetValid(pInternalWidget)) {
        return;
    }

    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);

    shWidget->SetPos({x, y});
}

// Set widget position relative to it's parent
GFX_INLINE void EnvBase::SetWidgetSize(WidgetImpl* pInternalWidget, int width, int height) {
    if (!IsWidgetValid(pInternalWidget)) {
        return;
    }

    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);

    gfx::math::SizeI size = shWidget->m_rcWidget.Size();

    size.x = width;
    size.y = height;
    shWidget->SetSize(size);
}

GFX_INLINE bool EnvBase::ScreenToClient(WidgetImpl* pInternalWidget, gfx::math::Point& ptScreen) {
    if (!IsWidgetValid(pInternalWidget)) {
        return false;
    }

    const gfx::math::Rect b = pInternalWidget->m_rcClient;
    ptScreen.x -= b.x1;
    ptScreen.y -= b.y1;

    return true;
}

GFX_INLINE bool EnvBase::ClientToScreen(WidgetImpl* pInternalWidget, gfx::math::Point& ptClient) {
    if (!IsWidgetValid(pInternalWidget)) {
        return false;
    }

    const gfx::math::Rect b = pInternalWidget->m_rcClient;
    ptClient.x += b.x1;
    ptClient.y += b.y1;

    return true;
}

GFX_INLINE unsigned long EnvBase::GetWidgetStyle(WidgetImpl* pInternalWidget) {
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return 0;
    }

    return shWidget->GetStyle();
}

GFX_INLINE void EnvBase::SetWidgetStyle(WidgetImpl* pInternalWidget, unsigned long newStyle) {
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return;
    }

    shWidget->SetStyle(newStyle);
    if (IsTopLevelWidget(pInternalWidget)) {
        InsertTopLevelWidget(shWidget);
    }
}

GFX_INLINE std::string EnvBase::GetWidgetText(WidgetImpl* pInternalWidget) {
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return "";
    }

    return pInternalWidget->m_text;
}

GFX_INLINE void EnvBase::SetWidgetText(WidgetImpl* pInternalWidget, std::string newText) {
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return;
    }

    pInternalWidget->m_text = newText;
}

GFX_INLINE bool EnvBase::SetFocus(WidgetImpl* pInternalWidget) {
    if (!pInternalWidget || !IsWidgetValid(pInternalWidget)) {
        ClearFocus();
        return false;
    }

    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        ClearFocus();
        return false;
    }

    if (auto current = s_pCurrentFocus.lock()) {
        if (current.get() == pInternalWidget) {
            return true;
        }

        if (IsWidgetValid(current.get())) {
            SendMessage(current.get(), WidgetMessage::KillFocus, pInternalWidget, nullptr);
            InvalidateWidget(current.get());
        }
    }

    s_pCurrentFocus = shWidget;
    SendMessage(pInternalWidget, WidgetMessage::SetFocus, nullptr, nullptr);
    InvalidateWidget(pInternalWidget);
    return true;
}

GFX_INLINE void EnvBase::ClearFocus() {
    if (auto current = s_pCurrentFocus.lock()) {
        s_pCurrentFocus.reset();
        if (IsWidgetValid(current.get())) {
            SendMessage(current.get(), WidgetMessage::KillFocus, nullptr, nullptr);
            InvalidateWidget(current.get());
        }
    } else {
        s_pCurrentFocus.reset();
    }
}

GFX_INLINE WidgetImpl* EnvBase::GetFocus() {
    if (auto current = s_pCurrentFocus.lock()) {
        if (IsWidgetValid(current.get())) {
            return current.get();
        }
    }

    return nullptr;
}

GFX_INLINE std::string EnvBase::GetClipboardText() {
#ifdef _WIN32
    if (!OpenClipboard(nullptr)) {
        return {};
    }

    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (!hData) {
        CloseClipboard();
        return {};
    }

    const wchar_t* text = static_cast<const wchar_t*>(GlobalLock(hData));
    std::string result = WideToUtf8(text);
    if (text) {
        GlobalUnlock(hData);
    }
    CloseClipboard();
    return result;
#else
    return {};
#endif
}

GFX_INLINE bool EnvBase::SetClipboardText(const std::string& text) {
#ifdef _WIN32
    std::wstring wide = Utf8ToWide(text);
    if (!OpenClipboard(nullptr)) {
        return false;
    }

    if (!EmptyClipboard()) {
        CloseClipboard();
        return false;
    }

    size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL hData = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hData) {
        CloseClipboard();
        return false;
    }

    void* target = GlobalLock(hData);
    if (!target) {
        GlobalFree(hData);
        CloseClipboard();
        return false;
    }

    std::memcpy(target, wide.c_str(), bytes);
    GlobalUnlock(hData);

    if (!SetClipboardData(CF_UNICODETEXT, hData)) {
        GlobalFree(hData);
        CloseClipboard();
        return false;
    }

    CloseClipboard();
    return true;
#else
    return false;
#endif
}

GFX_INLINE void EnvBase::EnumWindows(std::function<bool(WidgetImpl*, void*)> lpEnumFunc, void* lParam) {
    for (const auto& widget : m_topLevelWidgets) {
        if (!widget)
            continue;

        // Stop enumeration if callback returns false
        if (!lpEnumFunc(widget.get(), lParam))
            break;
    }
}

GFX_INLINE void EnvBase::RunApp(std::unique_ptr<gfx::GfxAppBase> app) {
    s_apps.emplace_back(std::move(app));
}

GFX_INLINE void EnvBase::SetMenu(WidgetImpl* pInternalWidget, std::shared_ptr<Menu> menu) {
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return;
    }

    pInternalWidget->SetMenu(menu);
}

GFX_INLINE Menu* EnvBase::GetMenu(WidgetImpl* pInternalWidget) {
    auto shWidget = m_widgetRegistry.GetShared(pInternalWidget);
    if (!shWidget) {
        return nullptr;
    }

    return pInternalWidget->GetMenu();
}

GFX_INLINE bool EnvBase::IsDescendantOrSelf(WidgetImpl* root, WidgetImpl* maybeDescendant) {
    if (!root || !maybeDescendant || !IsWidgetValid(root) || !IsWidgetValid(maybeDescendant)) {
        return false;
    }

    if (root == maybeDescendant) {
        return true;
    }

    auto current = m_widgetRegistry.GetShared(maybeDescendant);
    while (current) {
        auto parent = current->m_parent.lock();
        if (!parent) {
            return false;
        }
        if (parent.get() == root) {
            return true;
        }
        current = parent;
    }

    return false;
}

GFX_INLINE MouseCursor EnvBase::MouseCursorForHitTest(NcHitTest hitTest) {
    switch (hitTest) {
    case NcHitTest::Left:
    case NcHitTest::Right:
        return MouseCursor::SizeWE;
    case NcHitTest::Top:
    case NcHitTest::Bottom:
        return MouseCursor::SizeNS;
    case NcHitTest::TopLeft:
    case NcHitTest::BottomRight:
        return MouseCursor::SizeNWSE;
    case NcHitTest::TopRight:
    case NcHitTest::BottomLeft:
        return MouseCursor::SizeNESW;
    default:
        return MouseCursor::Arrow;
    }
}

GFX_INLINE void EnvBase::UpdateMouseCursor(int xScreen, int yScreen) {
    MouseCursor cursor = MouseCursor::Arrow;

    for (auto it = m_topLevelWidgets.rbegin(); it != m_topLevelWidgets.rend(); ++it) {
        WidgetImpl* widget = it->get();
        if (!widget || !widget->IsVisible()) {
            continue;
        }

        NcHitTest hitTest = widget->HitTest(xScreen, yScreen);
        if (hitTest == NcHitTest::Nowhere) {
            continue;
        }

        if (widget->m_windowState == WidgetWindowState::Normal) {
            cursor = MouseCursorForHitTest(hitTest);
        }
        break;
    }

    if (s_pCanvasHost) {
        s_pCanvasHost->SetMouseCursor(cursor);
    }
}

GFX_INLINE void EnvBase::NotifyWindowStateChanged(WidgetImpl* pInternalWidget) {
    if (!IsWidgetValid(pInternalWidget)) {
        return;
    }

    WidgetWindowState state = GetWidgetWindowState(pInternalWidget);
    SendMessage(pInternalWidget, WidgetMessage::WindowStateChanged, reinterpret_cast<void*>(static_cast<uintptr_t>(state)),
        nullptr);
}

GFX_INLINE std::vector<std::shared_ptr<WidgetImpl>> EnvBase::m_topLevelWidgets;
GFX_INLINE WidgetRegistry EnvBase::m_widgetRegistry;
GFX_INLINE CanvasHost* EnvBase::s_pCanvasHost = nullptr;
GFX_INLINE std::weak_ptr<WidgetImpl> EnvBase::s_pCurrentCapture;
GFX_INLINE MouseCaptureMode EnvBase::s_currentCaptureMode = MouseCaptureMode::Client;
GFX_INLINE std::weak_ptr<WidgetImpl> EnvBase::s_pCurrentFocus;
GFX_INLINE std::weak_ptr<WidgetImpl> EnvBase::s_pForegroundWidget;
GFX_INLINE gfx::math::Rect EnvBase::s_workArea{0, 0, 640, 480};
GFX_INLINE std::vector<std::unique_ptr<gfx::GfxAppBase>> EnvBase::s_apps;

} // namespace ui
} // namespace gfx
