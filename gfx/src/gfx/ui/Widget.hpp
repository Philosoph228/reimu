#pragma once

#include <gfx/GraphicsContext.hpp>
#include <gfx/math/Math.hpp>     // Using gfx::math::Rect
#include <gfx/ui/WidgetBase.hpp> // Using WidgetCreateStruct, WidgetMessage

namespace gfx {

class GraphicsContext;
class GfxAppBase;

namespace ui {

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
    virtual void OnNcPaint(GraphicsContext& gc);
    virtual void OnPaint(GraphicsContext& gc);
    virtual void OnNcMouseMove(int xLocal, int yLocal);
    virtual void OnNcMouseUp(int xLocal, int yLocal);
    virtual void OnNcMouseDown(int xLocal, int yLocal);
    virtual void OnMouseMove(int xLocal, int yLocal);
    virtual void OnMouseUp(int xLocal, int yLocal);
    virtual void OnMouseDown(int xLocal, int yLocal);
    virtual void OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight);
    virtual void OnSetFocus();
    virtual void OnKillFocus();
    virtual void OnKeyDown(const KeyEvent& event);
    virtual void OnKeyUp(const KeyEvent& event);
    virtual void OnChar(const CharEvent& event);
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

protected:
    WidgetImpl* m_hwnd;
    GfxAppBase* m_pApp;

private:
    bool m_isNcDragging = false;
    math::Point m_lastNcMouseScreenPos{0, 0};

    static Widget* m_currentWidget;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/Widget.inl>
