#pragma once

namespace gfx {
namespace ui {
namespace widgets {

GFX_INLINE void GfxEdit::OnCreate() {
}

GFX_INLINE void GfxEdit::OnPaint(gfx::GraphicsContext& gc) {
    Widget::OnPaint(gc);

    gfx::math::Rect rcClient = GetClientRect();

    // Draw background
    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xFFFFFFFF);
    gc.DrawRectangle(rcClient, true);
    gc.SetColor(prevColor);

    auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
    gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
    std::string text = GetText();
    auto textSize = tilemap.GetStringMetrics(text);
    int x = 4;
    int y = (rcClient.Height() - textSize.height) / 2;
    tilemap.DrawString(gc, text, x, y);
}

GFX_INLINE void GfxEdit::OnMouseDown(int x, int y) {
}

} // namespace widgets
} // namespace ui
} // namespace gfx
