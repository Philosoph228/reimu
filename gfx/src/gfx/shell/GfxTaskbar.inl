#include "precomp.hpp"

#include "GfxTaskbar.hpp"
#include <gfx/BitmapFont.hpp>
#include <gfx/ui/EnvBase.hpp>

GFX_INLINE void gfx::shell::GfxTaskbar::PreCreate(gfx::ui::WidgetCreateStruct& wcs) {
    gfx::ui::Widget::PreCreate(wcs);
    wcs.style = gfx::ui::WidgetStyle::ClientEdge | gfx::ui::WidgetStyle::TopMost;
}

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
    MeasureTaskButtons();

    auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
    gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
    uint32_t prevColor = gc.GetColor();

    for (const auto& taskButton : m_taskButtons) {
        if (!taskButton.widget || !gfx::ui::EnvBase::IsWidgetValid(taskButton.widget)) {
            continue;
        }

        bool isForeground = gfx::ui::EnvBase::GetForegroundWidget() == taskButton.widget
            && gfx::ui::EnvBase::GetWidgetWindowState(taskButton.widget) != gfx::ui::WidgetWindowState::Minimized;
        gc.SetColor(0xD3CEC7FF);
        gc.DrawRectangle(taskButton.rc, true);
        gfx::ui::FrameRect(gc, taskButton.rc, isForeground ? gfx::ui::EdgeStyle::Sunken : gfx::ui::EdgeStyle::Raised);

        std::string text = gfx::ui::EnvBase::GetWidgetText(taskButton.widget);
        auto metrics = tilemap.GetStringMetrics(text);
        int textX = taskButton.rc.x1 + 8 + (isForeground ? 1 : 0);
        int textY = taskButton.rc.y1 + (taskButton.rc.Height() - metrics.height) / 2 + (isForeground ? 1 : 0);
        gc.SetColor(0x000000FF);
        tilemap.DrawString(gc, text, textX, textY);
    }

    gc.SetColor(prevColor);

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

GFX_INLINE void gfx::shell::GfxTaskbar::OnMouseDown(int x, int y) {
    int buttonIndex = TaskButtonHitTest(x, y);
    if (buttonIndex < 0) {
        return;
    }

    gfx::ui::WidgetImpl* widget = m_taskButtons[buttonIndex].widget;
    if (!widget || !gfx::ui::EnvBase::IsWidgetValid(widget)) {
        return;
    }

    if (gfx::ui::EnvBase::GetWidgetWindowState(widget) == gfx::ui::WidgetWindowState::Minimized) {
        gfx::ui::EnvBase::RestoreWidget(widget);
    } else if (gfx::ui::EnvBase::GetForegroundWidget() == widget) {
        gfx::ui::EnvBase::MinimizeWidget(widget);
    } else {
        gfx::ui::EnvBase::BringWidgetToFront(widget);
    }

    Invalidate();
}

GFX_INLINE void gfx::shell::GfxTaskbar::OnDisplayChange(int newColorDepth, int newDisplayWidth, int newDisplayHeight) {
    // gfx::ui::EnvBase::
    // gfx::ui::EnvBase::SetWidgetPos(this, )
    static constexpr int TASKBAR_HEIGHT = 32;

    SetWidgetSize(newDisplayWidth, TASKBAR_HEIGHT);
    SetWidgetPos(0, newDisplayHeight - TASKBAR_HEIGHT);
    gfx::ui::EnvBase::SetWorkArea({0, 0, newDisplayWidth, newDisplayHeight - TASKBAR_HEIGHT});
    gfx::ui::EnvBase::BringWidgetToFront(GetHandle());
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

GFX_INLINE void gfx::shell::GfxTaskbar::MeasureTaskButtons() {
    m_taskButtons.clear();

    gfx::math::Rect rcClient = GetClientRect();
    int x = 108;
    int y = 4;
    int height = std::max(0, rcClient.Height() - 8);
    int width = 140;
    int gap = 4;

    gfx::ui::EnvBase::EnumWindows(
        [&](gfx::ui::WidgetImpl* widget, void*) {
            if (!widget || widget == GetHandle()) {
                return true;
            }

            if ((gfx::ui::EnvBase::GetWidgetStyle(widget) & gfx::ui::WidgetStyle::Overlapped) == 0) {
                return true;
            }

            gfx::math::Rect rc{x, y, x + width, y + height};
            if (rc.x2 <= rcClient.x2 - 4) {
                m_taskButtons.push_back({widget, rc});
                x += width + gap;
            }

            return true;
        },
        nullptr);
}

GFX_INLINE int gfx::shell::GfxTaskbar::TaskButtonHitTest(int x, int y) const {
    for (size_t i = 0; i < m_taskButtons.size(); ++i) {
        if (m_taskButtons[i].rc.IsPointIn(x, y)) {
            return static_cast<int>(i);
        }
    }

    return -1;
}
