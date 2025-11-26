#pragma once

#include <gfx/math/Math.hpp>     // Using gfx::math::Rect
#include <gfx/ui/WidgetBase.hpp> // Using WidgetMessage, InternalMouseEvenType, WidgetProc

namespace gfx {
class GraphicsContext;
}

namespace gfx {
namespace ui {

class WidgetImpl : public std::enable_shared_from_this<WidgetImpl> {
    friend class GfxAppBase;
    friend class EnvBase;

public:
    WidgetImpl();

    // Translate this widget and all children by dx, dy
    void Translate(int dx, int dy);

private:
    int CallMessage(WidgetMessage message, void* wParam, void* lParam);
    virtual void Draw(gfx::GraphicsContext& gc);
    void SetParent(std::shared_ptr<WidgetImpl> newParent);
    void AddChild(const std::shared_ptr<WidgetImpl>& child);
    void RemoveChild(const std::shared_ptr<WidgetImpl>& child);
    void Show(bool fVisible);
    bool IsVisible() const;
    void SetText(const std::string& text);
    std::string GetText() const;
    unsigned int GetStyle() const;
    void SetStyle(unsigned int style);
    gfx::math::Rect GetClientRect() const;
    void SetWidgetProc(WidgetProc newProc);
    WidgetProc GetWidgetProc() const;
    // Is widget rect contains point in screen coordinates
    bool ContainsPoint(int xScreen, int yScreen);
    bool ContainsPoint(gfx::math::Point ptScreen);
    bool FireMouseEvent(InternalMouseEventType type, int xScreen, int yScreen);
    void SetSize(gfx::math::SizeI newSize);
    void RecalcClientRect();
    void SetPos(gfx::math::Point newPos);

    std::weak_ptr<WidgetImpl> m_parent;
    std::vector<std::shared_ptr<WidgetImpl>> m_children;

private:
    bool m_fVisible = false;
    gfx::math::Rect m_rcWindow;
    gfx::math::Rect m_rcClient;
    gfx::math::Rect m_rcClientOffsets = {0, 0, 0, 0};
    std::string m_text;
    WidgetProc m_widgetProc;
    unsigned int m_style;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/WidgetImpl.inl>
