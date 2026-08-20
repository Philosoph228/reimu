#pragma once

#include "Menu.hpp"

namespace gfx {
namespace ui {

GFX_INLINE void Menu::AddItem(MenuItem::Kind kind, std::string label, std::shared_ptr<Menu> fold) {
    MenuItem mi{};

    mi.m_kind = kind;

    // Do not set label for separator
    if (kind != MenuItem::Kind::Separator) {
        mi.m_label = label;
    }

    // Set child menu weak ref for folded
    if (kind == MenuItem::Kind::Fold) {
        mi.m_fold = fold;
    }

    m_items.push_back(std::move(mi));
}

GFX_INLINE const std::vector<Menu::MenuItem>& Menu::GetItems() const {
    return m_items;
}

} // namespace ui
} // namespace gfx
