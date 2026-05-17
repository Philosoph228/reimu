#pragma once

namespace gfx {
namespace ui {
namespace widgets {

GFX_INLINE void GfxListView::AddItem(ListItem item, unsigned int style) {
    InternalItem ii{};
    ii.li = item;
    ii.di.styles = style;
    m_items.push_back(std::move(ii));
}

GFX_INLINE void GfxListView::AddColumn(std::string label, unsigned int width) {
    InternalColumn ic{};
    ic.col.label = label;
    ic.col.width = width;
    m_columns.push_back(ic);
}

GFX_INLINE void GfxListView::OnCreate() {
    AddColumn("Name", 150);
    AddColumn("Date modified", 100);
    AddColumn("Type", 100);
    AddColumn("Size", 50);

    AddItem("src");
    AddItem("res");
    AddItem("panitent.ico", GfxItemStyles::Selected);
    AddItem("main.c");
    AddItem("precomp.h");
    AddItem("The quick brown fox jumps over the lazy dog");
}

GFX_INLINE void GfxListView::OnPaint(gfx::GraphicsContext& gc) {
    gfx::math::Rect rcClient = GetClientRect();

    // Draw background
    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xFFFFFFFF);
    gc.DrawRectangle(rcClient, true);
    gc.SetColor(prevColor);

    // Draw columns
    DrawColumns(gc);

    for (InternalItem& item : m_items) {
        DrawItem(gc, item);
    }
}

GFX_INLINE void GfxListView::CalcColumns() {
    gfx::math::Rect rcClient = GetClientRect();

    gfx::math::Rect rcHeader = rcClient;
    rcHeader.y2 = rcHeader.y1 + ITEM_HEIGHT;

    gfx::math::Rect rcColumn = rcHeader;
    rcColumn.x2 = rcColumn.x1;
    for (auto& col : m_columns) {
        rcColumn.x2 = rcColumn.x1 + col.col.width;
        col.rc = rcColumn;
        rcColumn.Translate(rcColumn.Width(), 0);
    }
}

GFX_INLINE void GfxListView::DrawColumns(gfx::GraphicsContext& gc) {
    gfx::math::Rect rcClient = GetClientRect();
    gfx::math::Rect rcHeader = rcClient;
    rcHeader.y2 = rcHeader.y1 + ITEM_HEIGHT;

    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xD3CEC7FF);

    gfx::math::Rect rcLast{};
    for (auto& col : m_columns) {
        gc.DrawRectangle(col.rc, true);
        gfx::ui::FrameRect(gc, col.rc, gfx::ui::EdgeStyle::Raised);

        auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
        gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
        std::string text = col.col.label;
        auto textSize = tilemap.GetStringMetrics(text);
        int x = col.rc.x1 + 4;
        int y = col.rc.y1 + (col.rc.Height() - textSize.height) / 2;
        uint32_t prevColor = gc.GetColor();
        gc.SetColor(0x000000FF);
        tilemap.DrawString(gc, text, x, y);
        gc.SetColor(prevColor);
        rcLast = col.rc;
    }

    // Span
    rcLast.Translate(rcLast.Width(), 0);
    rcLast.x2 = rcClient.x2;
    gc.DrawRectangle(rcLast, true);
    gfx::ui::FrameRect(gc, rcLast, gfx::ui::EdgeStyle::Raised);

    gc.SetColor(prevColor);
}

GFX_INLINE void GfxListView::CalcItemRects() {
    gfx::math::Rect rcClient = GetClientRect();
    gfx::math::Rect rcView = rcClient;
    rcView.y1 += ITEM_HEIGHT;

    gfx::math::Rect rcItem = rcView;
    rcItem.y2 = rcItem.y1 + ITEM_HEIGHT;
    for (auto& item : m_items) {
        item.di.rcItem = rcItem;
        rcItem.Translate(0, ITEM_HEIGHT);
    }
}

GFX_INLINE void GfxListView::DrawItem(gfx::GraphicsContext& gc, InternalItem item) {
    CalcColumns();
    CalcItemRects();

    uint32_t prevColor = gc.GetColor();

    if (item.di.styles & GfxItemStyles::Selected) {
        gc.SetColor(0x000088FF);
        gc.DrawRectangle(item.di.rcItem, true);
        gc.SetColor(prevColor);
    }

    {
        auto bmIcons = gfx::Bitmap::FromRawData(gfx::g_iconsData, 64, 16, gfx::Bitmap::Depth::Bpp32);
        gfx::Tilemap tilemap(&bmIcons, gfx::math::SizeI(16, 16));
        tilemap.DrawTile(gc, 1, item.di.rcItem.x1 + 2, item.di.rcItem.y1 + 2, false);
    }

    auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
    gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
    std::string text = item.li;
    auto textSize = tilemap.GetStringMetrics(text);
    int x = item.di.rcItem.x1 + 6 + 16;
    int y = item.di.rcItem.y1 + (item.di.rcItem.Height() - textSize.height) / 2;

    if (item.di.styles & GfxItemStyles::Selected) {
        prevColor = gc.GetColor();
        gc.SetColor(0xFFFFFFFF);
    }

    tilemap.DrawString(gc, text, x, y);

    gc.SetColor(prevColor);
}

GFX_INLINE void GfxListView::OnMouseDown(int x, int y) {
    for (auto& item : m_items) {
        item.di.styles &= ~GfxItemStyles::Selected;
    }

    for (auto& item : m_items) {
        if (item.di.rcItem.IsPointIn(x, y)) {
            item.di.styles |= GfxItemStyles::Selected;
            Invalidate();
        }
    }
}

} // namespace widgets
} // namespace ui
} // namespace gfx
