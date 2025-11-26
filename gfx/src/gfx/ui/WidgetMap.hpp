#pragma once

namespace gfx {
namespace ui {

class Widget;
class WidgetImpl;

class WidgetMap {
private:
    WidgetMap() = default;

public:
    Widget* GetWidget(WidgetImpl* hwnd) const;
    void Add(WidgetImpl* hwnd, Widget* widget);
    void Clear();
    void Remove(WidgetImpl* hwnd);
    void Remove(Widget* widget);
    static WidgetMap& Instance();

private:
    std::map<WidgetImpl*, Widget*> m_widgetMap;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/WidgetMap.inl>
