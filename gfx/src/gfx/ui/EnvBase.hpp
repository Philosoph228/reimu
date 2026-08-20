#pragma once

#include <gfx/ui/WidgetBase.hpp>
#include <gfx/ui/WidgetRegistry.hpp>

namespace gfx {
class GfxAppBase;
}

class gfx::GraphicsContext;

namespace gfx {
namespace ui {

class CanvasHost;
class WidgetImpl;

class EnvBase {
public:
    EnvBase() = default;
    virtual ~EnvBase() = default;

    static void SetCanvasHost(CanvasHost* pCanvasHost);
    static CanvasHost* GetCanvasHost();
    static bool SetCapture(WidgetImpl* pWidget, MouseCaptureMode mode = MouseCaptureMode::Client);
    static void ReleaseCapture();
    static void Draw(gfx::GraphicsContext& gc, Region updateRegion);
    static void FireMouseEvent(InternalMouseEventType type, int xScreen, int yScreen);
    static bool FireKeyDown(KeyEvent event);
    static bool FireKeyUp(KeyEvent event);
    static bool FireChar(CharEvent event);
    static void BringWidgetToFront(WidgetImpl* pInternalWidget);
    static WidgetImpl* GetForegroundWidget();
    static void InvalidateWidget(WidgetImpl* pInternalWidget);
    static bool IsWidgetValid(WidgetImpl* pInternalWidget);
    static bool IsTopLevelWidget(WidgetImpl* pInternalWidget);
    static WidgetImpl* CreateWidget(WidgetProc pWidgetProc, std::string text, unsigned int style, int x, int y, int cx,
        int cy, WidgetImpl* parent);
    static bool CloseWidget(WidgetImpl* pInternalWidget);
    static void DestroyWidget(WidgetImpl* pInternalWidget);
    static bool MinimizeWidget(WidgetImpl* pInternalWidget);
    static bool MaximizeWidget(WidgetImpl* pInternalWidget);
    static bool RestoreWidget(WidgetImpl* pInternalWidget);
    static WidgetWindowState GetWidgetWindowState(WidgetImpl* pInternalWidget);
    static void SetWorkArea(const gfx::math::Rect& rcWorkArea);
    static gfx::math::Rect GetWorkArea();
    static int DefWidgetProc(WidgetImpl* pInternalWidget, WidgetMessage message, void* wParam, void* lParam);
    static int SendMessage(WidgetImpl* pInternalWidget, WidgetMessage message, void* wParam, void* lParam);
    static void ShowWidget(WidgetImpl* pInternalWidget, bool fVisible);
    static WidgetImpl* GetParent(WidgetImpl* pInternalWidget);
    static void SetParent(WidgetImpl* pInternalWidget, WidgetImpl* pParent);
    static bool GetWidgetRect(WidgetImpl* pInternalWidget, gfx::math::Rect& rc);
    static bool GetClientRect(WidgetImpl* pInternalWidget, gfx::math::Rect& rc);
    // Set widget position relative to it's parent
    static void SetWidgetPos(WidgetImpl* pInternalWidget, int x, int y);
    // Set widget position relative to it's parent
    static void SetWidgetSize(WidgetImpl* pInternalWidget, int width, int height);
    static bool ScreenToClient(WidgetImpl* pInternalWidget, gfx::math::Point& ptScreen);
    static bool ClientToScreen(WidgetImpl* pInternalWidget, gfx::math::Point& ptClient);
    static unsigned long GetWidgetStyle(WidgetImpl* pInternalWidget);
    static void SetWidgetStyle(WidgetImpl* pInternalWidget, unsigned long newStyle);
    static std::string GetWidgetText(WidgetImpl* pInternalWidget);
    static void SetWidgetText(WidgetImpl* pInternalWidget, std::string newText);
    static bool SetFocus(WidgetImpl* pInternalWidget);
    static void ClearFocus();
    static WidgetImpl* GetFocus();
    static std::string GetClipboardText();
    static bool SetClipboardText(const std::string& text);
    static void EnumWindows(std::function<bool(WidgetImpl*, void*)> lpEnumFunc, void* lParam);
    static void RunApp(std::unique_ptr<gfx::GfxAppBase> app);
    static void SetMenu(WidgetImpl* pInternalWidget, std::shared_ptr<Menu> menu);
    static Menu* GetMenu(WidgetImpl* pInternalWidget);

private:
    static void InsertTopLevelWidget(const std::shared_ptr<WidgetImpl>& widget);
    static bool IsDescendantOrSelf(WidgetImpl* root, WidgetImpl* maybeDescendant);
    static MouseCursor MouseCursorForHitTest(NcHitTest hitTest);
    static void UpdateMouseCursor(int xScreen, int yScreen);
    static void NotifyWindowStateChanged(WidgetImpl* pInternalWidget);

    static std::vector<std::shared_ptr<WidgetImpl>> m_topLevelWidgets;
    static WidgetRegistry m_widgetRegistry;
    static CanvasHost* s_pCanvasHost;
    static std::weak_ptr<WidgetImpl> s_pCurrentCapture;
    static MouseCaptureMode s_currentCaptureMode;
    static std::weak_ptr<WidgetImpl> s_pCurrentFocus;
    static std::weak_ptr<WidgetImpl> s_pForegroundWidget;
    static gfx::math::Rect s_workArea;
    static std::vector<std::unique_ptr<gfx::GfxAppBase>> s_apps;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/EnvBase.inl>
