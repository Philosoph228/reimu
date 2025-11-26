#pragma once

#include <gfx/ui/WidgetImpl.hpp>

namespace gfx {
namespace ui {

GFX_INLINE void WidgetRegistry::Register(std::shared_ptr<WidgetImpl> widget) {
    m_widgets.insert(widget);
}

GFX_INLINE void WidgetRegistry::Unregister(WidgetImpl* widget) {
    for (auto it = m_widgets.begin(); it != m_widgets.end(); ++it) {
        if (it->get() == widget) {
            m_widgets.erase(it);
            return;
        }
    }
}

GFX_INLINE bool WidgetRegistry::IsWidget(const WidgetImpl* widget) const {
    for (const auto& w : m_widgets) {
        if (w.get() == widget) {
            return true;
        }
    }
    return false;
}

GFX_INLINE std::shared_ptr<WidgetImpl> WidgetRegistry::GetShared(WidgetImpl* raw) {
    for (const auto& w : m_widgets) {
        if (w.get() == raw) {
            return w;
        }
    }
    return nullptr;
}

} // namespace ui
} // namespace gfx
