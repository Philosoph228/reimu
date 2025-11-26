#pragma once

#include <gfx/ui/WidgetImpl.hpp>

namespace gfx {
namespace ui {

class WidgetImpl;

class WidgetRegistry {
public:
    void Register(std::shared_ptr<WidgetImpl> widget);
    void Unregister(WidgetImpl* widget);
    bool IsWidget(const WidgetImpl* widget) const;
    std::shared_ptr<WidgetImpl> GetShared(WidgetImpl* raw);

private:
    std::unordered_set<std::shared_ptr<WidgetImpl>> m_widgets;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/WidgetRegistry.inl>
