#pragma once

namespace gfx {

namespace ui {

class Menu {
public:
    class MenuItem {
    public:
        enum Kind {
            Label,
            Separator,
            Fold
        };

        std::string m_label;
        uint32_t m_commandId = 0;
        Kind m_kind = Label;
        std::weak_ptr<Menu> m_fold;
    };

    void AddItem(MenuItem::Kind kind, std::string label = "", std::shared_ptr<Menu> fold = nullptr);
    const std::vector<MenuItem>& GetItems() const;

private:
    std::vector<MenuItem> m_items;
};

} // namespace ui
} // namespace gfx

#include <gfx/ui/Menu.inl>
