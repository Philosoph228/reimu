#pragma once

#include <gfx/GraphicsContext.hpp>
#include <gfx/math/Math.hpp>     // Using gfx::math::Rect
#include <gfx/ui/WidgetBase.hpp> // Using WidgetCreateStruct, WidgetMessage

namespace gfx {

class GraphicsContext;
class GfxAppBase;

namespace ui {

class Menu;

class WidgetImpl;

class Widget {
public:
    Widget() = default;
    virtual ~Widget() = default;

    virtual WidgetImpl* Create(WidgetImpl* pParent);
    void Show(bool fVisible);
    void SetParent(WidgetImpl* pInternalWidget);
    WidgetImpl* GetParent();
    WidgetImpl* GetHandle() const;
    void SetHandle(WidgetImpl* pInternalWidget);
    virtual void PreCreate(WidgetCreateStruct& wcs);
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnCommand(void* wParam, void* lParam);
    virtual void OnSize(int newWidth, int newHeight);
    virtual void OnNcCalc(math::Rect& rc);
    virtual NcHitTest OnNcHitTest(int xWidget, int yWidget);
    virtual void OnNcPaint(GraphicsContext& gc);
    virtual void OnPaint(GraphicsContext& gc);
    virtual void OnNcMouseMove(const NcMouseEvent& event);
    virtual void OnNcMouseUp(const NcMouseEvent& event);
    virtual void OnNcMouseDown(const NcMouseEvent& event);
    virtual void OnNcMouseDoubleClick(const NcMouseEvent& event);
    virtual void OnMouseMove(int xLocal, int yLocal);
    virtual void OnMouseUp(int xLocal, int yLocal);
    virtual void OnMouseDown(int xLocal, int yLocal);
    virtual void OnMouseDoubleClick(int xLocal, int yLocal);
    virtual void OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight);
    virtual void OnSetFocus();
    virtual void OnKillFocus();
    virtual void OnKeyDown(const KeyEvent& event);
    virtual void OnKeyUp(const KeyEvent& event);
    virtual void OnChar(const CharEvent& event);
    virtual bool OnClose();
    virtual void OnGetMinMaxInfo(MinMaxInfo& info);
    virtual void OnWindowStateChanged(WidgetWindowState state);
    void Invalidate();
    unsigned int GetStyle() const;
    void SetStyle(unsigned int newStyle) const;
    std::string GetText() const;
    void SetText(const std::string& text);
    void SetInternal(WidgetImpl* pInternalWidget);
    static int StaticWidgetProc(WidgetImpl* hwnd, WidgetMessage message, void* wParam, void* lParam);
    int WidgetProc(WidgetImpl* hwnd, WidgetMessage message, void* wParam, void* lParam);
    void SetWidgetSize(int width, int height);
    void SetWidgetPos(int x, int y);
    math::Rect GetWidgetRect() const;
    math::Rect GetClientRect() const;
    void SetMenu(std::shared_ptr<Menu> menu);
    Menu* GetMenu() const;

protected:
    WidgetImpl* m_hwnd;
    GfxAppBase* m_pApp;

private:
    enum class NcAction {
        None,
        Move,
        Size,
        Button,
    };

    void ResetNcTracking();
    void SetWidgetScreenRect(const math::Rect& rcScreen);

    NcAction m_ncAction = NcAction::None;
    NcHitTest m_activeNcHit = NcHitTest::Nowhere;
    NcHitTest m_hotNcHit = NcHitTest::Nowhere;
    math::Point m_ncStartMouseScreenPos{0, 0};
    math::Rect m_ncStartWidgetRect{};

    static Widget* m_currentWidget;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/Widget.inl>
