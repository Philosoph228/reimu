#pragma once

#include <gfx/ui/EnvBase.hpp>    // Using EnvBase
#include <gfx/ui/Widget.hpp>     // Using Widget
#include <gfx/ui/WidgetImpl.hpp> // Using WidgetImpl

namespace gfx {
namespace ui {

GFX_INLINE Widget* WidgetMap::GetWidget(WidgetImpl* hwnd) const {
    auto it = m_widgetMap.find(hwnd);
    return it != m_widgetMap.end() ? it->second : nullptr;
}

GFX_INLINE void WidgetMap::Add(WidgetImpl* hwnd, Widget* widget) {
    if (hwnd && !GetWidget(hwnd)) {
        m_widgetMap.insert(std::make_pair(hwnd, widget));
    }
}

GFX_INLINE void WidgetMap::Clear() {
    for (const auto& pair : m_widgetMap) {
        WidgetImpl* hwnd = pair.first;
        if (EnvBase::IsWidgetValid(hwnd)) {
            EnvBase::DestroyWidget(hwnd);
        }
    }
    m_widgetMap.clear();
}

GFX_INLINE void WidgetMap::Remove(WidgetImpl* hwnd) {
    m_widgetMap.erase(hwnd);
}

GFX_INLINE void WidgetMap::Remove(Widget* widget) {
    for (auto it = m_widgetMap.begin(); it != m_widgetMap.end(); ++it) {
        if (widget == it->second) {
            m_widgetMap.erase(it);
            return;
        }
    }
}

GFX_INLINE WidgetMap& WidgetMap::Instance() {
    static WidgetMap instance;
    return instance;
}

} // namespace ui
} // namespace gfx
