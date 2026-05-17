#include "precomp.hpp"

#include "GfxTaskbar.hpp"
#include <gfx/ui/EnvBase.hpp>

GFX_INLINE void gfx::shell::GfxTaskbar::OnCreate() {
    m_startButton.Create(GetHandle());
    m_startButton.SetText("Start");
    m_startButton.SetWidgetSize(100, 24);
    m_startButton.Show(true);
}

GFX_INLINE void gfx::shell::GfxTaskbar::OnSize(int newWidth, int newHeight) {
    Widget::OnSize(newWidth, newHeight);

    m_startButton.SetWidgetPos(2, 2);
    m_startButton.SetWidgetSize(100, newHeight - 4);
}

GFX_INLINE void gfx::shell::GfxTaskbar::OnPaint(gfx::GraphicsContext& gc) {
    Widget::OnPaint(gc);

    // gfx::math::Rect rcClient = GetClientRect();
    //
    // // Draw background
    // uint32_t prevColor = gc.GetColor();
    // gc.SetColor(0xFFFFFFFF);
    // gc.DrawRectangle(rcClient, true);
    // gc.SetColor(prevColor);
    //
    // auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
    // gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
    // std::string text = GetText();
    // auto textSize = tilemap.GetStringMetrics(text);
    // int x = 4;
    // int y = (rcClient.Height() - textSize.height) / 2;
    // tilemap.DrawString(gc, text, x, y);
}

GFX_INLINE void gfx::shell::GfxTaskbar::OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight) {
    // gfx::ui::EnvBase::
    // gfx::ui::EnvBase::SetWidgetPos(this, )
    static constexpr int TASKBAR_HEIGHT = 32;

    SetWidgetSize(newDisplayWidth, TASKBAR_HEIGHT);
    SetWidgetPos(0, newDisplayHeight - TASKBAR_HEIGHT);
}

GFX_INLINE void gfx::shell::GfxTaskbar::OnCommand(void* wParam, void* lParam) {
    gfx::ui::WidgetImpl* pStartImpl = m_start.GetHandle();
    if (pStartImpl && gfx::ui::EnvBase::IsWidgetValid(pStartImpl)) {
        gfx::ui::EnvBase::DestroyWidget(pStartImpl);
    } else {
        m_start.Create(nullptr);
        m_start.SetWidgetSize(200, 480);

        auto rc = this->GetWidgetRect();
        m_start.SetWidgetPos(0, rc.TopLeft().y - 480);
        m_start.Show(true);
    }
}
