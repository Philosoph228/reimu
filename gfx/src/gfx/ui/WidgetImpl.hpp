#pragma once

#include <gfx/math/Math.hpp>     // Using gfx::math::Rect
#include <gfx/ui/WidgetBase.hpp> // Using WidgetMessage, InternalMouseEvenType, WidgetProc
#include <gfx/ui/Menu.hpp>

namespace gfx {
struct Region;
class GraphicsContext;
}

namespace gfx {
namespace ui {

class Menu;

class WidgetImpl : public std::enable_shared_from_this<WidgetImpl> {
    friend class EnvBase;

public:
    WidgetImpl();

private:
    void Draw(gfx::GraphicsContext& gc, Region updateRegion);

    std::shared_ptr<WidgetImpl> GetParent() const;
    void SetParent(std::shared_ptr<WidgetImpl> newParent);

    void AddChild(const std::shared_ptr<WidgetImpl>& child);
    void RemoveChild(const std::shared_ptr<WidgetImpl>& child);

    bool IsVisible() const;
    void Show(bool fVisible);

    std::string GetText() const;
    void SetText(const std::string& text);

    unsigned int GetStyle() const;
    void SetStyle(unsigned int style);

    math::Rect GetClientRect() const;
    void SetWidgetProc(WidgetProc newProc);

    WidgetProc GetWidgetProc() const;
    // Is widget rect contains point in screen coordinates

    bool ContainsPoint(int xScreen, int yScreen);
    bool ContainsPoint(math::Point ptScreen);

    WidgetImpl* FindMouseTarget(int xScreen, int yScreen);
    NcHitTest HitTest(int xScreen, int yScreen);
    bool FireMouseEvent(InternalMouseEventType type, int xScreen, int yScreen,
        MouseCaptureMode captureMode = MouseCaptureMode::Client, bool isCaptureDispatch = false);

    void SetSize(math::SizeI newSize);
    void SetPos(math::Point newPos);

    int CallMessage(WidgetMessage message, void* wParam, void* lParam);

    int DefWidgetProc(WidgetImpl* pWidgetImpl, WidgetMessage message, void* wParam, void* lParam);

    Menu* GetMenu() const;

    void SetMenu(std::shared_ptr<Menu> menu);

private:
    // Internal use -------------------------------------------


    // MODIFIERS ----------------------------------------------

    // Transform math::Rect from client area coordinates to screen by reference
    void ClientToScreenRef(math::Rect& rcClient) const {
        rcClient.Translate(m_rcClient.TopLeft());
    }

    // Transform math::Rect from widget bounding box coordinates coordinates to screen by reference
    void WidgetToScreenRef(math::Rect& rcWidget) const {
        rcWidget.Translate(m_rcWidget.TopLeft());
    }

    // Transform math::Rect from screen coordinates to client area by reference
    void ScreenToClientRef(math::Rect& rcScreen) const {
        rcScreen.Translate(-m_rcClient.TopLeft());
    }

    // Transform math::Rect from screen coordinates to widget bounding box by reference
    void ScreenToWidgetRef(math::Rect& rcScreen) const {
        rcScreen.Translate(-m_rcWidget.TopLeft());
    }

    // COPY HELPERS -------------------------------------------

    // Transform math::Rect from screen coordinates to client area by return
    [[nodiscard]] math::Rect ClientToClient(math::Rect rcClient) const {
        ClientToScreenRef(rcClient);
        return rcClient;
    }

    // Transform math::Rect from screen coordinates to widget bounding box by return
    [[nodiscard]] math::Rect WidgetToScreen(math::Rect rcWidget) const {
        ScreenToWidgetRef(rcWidget);
        return rcWidget;
    }

    // Transform math::Rect from screen coordinates to client area by return
    [[nodiscard]] math::Rect ScreenToClient(math::Rect rcScreen) const {
        ScreenToClientRef(rcScreen);
        return rcScreen;
    }

    // Transform math::Rect from screen coordinates to widget bounding box by return
    [[nodiscard]] math::Rect ScreenToWidget(math::Rect rcScreen) const {
        ScreenToWidgetRef(rcScreen);
        return rcScreen;
    }

    // Calculate client area from widget bounding box
    void RecalcClientRect();

    // Translate this widget and all children by dx, dy
    void Translate(int dx, int dy);

    WidgetProc m_widgetProc;

    math::Rect m_rcWidget;
    math::Rect m_rcClient;

    math::Rect m_rcClientOffsets = {0, 0, 0, 0};
    unsigned int m_style;
    bool m_fVisible = false;
    WidgetWindowState m_windowState = WidgetWindowState::Normal;
    math::Rect m_restoreRect{};
    std::string m_text;
    std::weak_ptr<WidgetImpl> m_parent;
    std::vector<std::shared_ptr<WidgetImpl>> m_children;
    std::weak_ptr<Menu> m_menu;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/WidgetImpl.inl>
