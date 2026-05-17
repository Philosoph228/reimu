#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

namespace gfx {
namespace ui {
namespace widgets {

class GfxListView : public gfx::ui::Widget {
public:
    struct GfxItemStyles {
        static constexpr unsigned int Selected = 1;
    };

    struct GfxDrawItem {
        gfx::math::Rect rcItem;
        uint8_t styles;
    };

    using ListItem = std::string;

    struct InternalItem {
        ListItem li;
        GfxDrawItem di;
    };

    struct Column {
        std::string label;
        int width;
    };

    struct InternalColumn {
        Column col;
        gfx::math::Rect rc;
    };

    GfxListView() = default;
    ~GfxListView() override = default;

    static constexpr int ITEM_HEIGHT = 20;

public:
    void AddItem(ListItem item, unsigned int style = 0);
    void AddColumn(std::string label, unsigned int width = 100);

protected:
    void OnCreate() override;
    void OnPaint(gfx::GraphicsContext& gc) override;

private:
    void CalcColumns();
    void DrawColumns(gfx::GraphicsContext& gc);
    void CalcItemRects();
    void DrawItem(gfx::GraphicsContext& gc, InternalItem item);
    void OnMouseDown(int x, int y) override;

    std::vector<InternalItem> m_items;
    std::vector<InternalColumn> m_columns;
};

} // namespace widgets
} // namespace ui
} // namespace gfx

#include <gfx/ui/widgets/GfxListView.inl>
