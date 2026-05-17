#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp> // Using EnvBase
#include <gfx/ui/Widget.hpp>

GFX_INLINE gfx::ui::WidgetImpl* panitent::AppFrame::Create(gfx::ui::WidgetImpl* hParent) {
    using namespace gfx::ui;

    WidgetImpl* hAppFrame = Widget::Create(hParent);

    return hAppFrame;
}

GFX_INLINE void panitent::AppFrame::OnCreate() {
    SetText("Panit.ent");
    gfx::ui::Widget::OnCreate();
}

GFX_INLINE void panitent::AppFrame::OnCommand(void* wParam, void* lParam) {
    gfx::ui::Widget::OnCommand(wParam, lParam);
    Invalidate();
}

GFX_INLINE void panitent::AppFrame::OnSize(int newWidth, int newHeight) {
    gfx::ui::Widget::OnSize(newWidth, newHeight);
    UpdateLayout();
}

GFX_INLINE void panitent::AppFrame::PreCreate(gfx::ui::WidgetCreateStruct& wcs) {
    wcs.style = gfx::ui::WidgetStyle::Overlapped;
}

GFX_INLINE void panitent::AppFrame::OnPaint(gfx::GraphicsContext& gc) {

    gfx::ui::Widget::OnPaint(gc);
    gfx::math::Rect rcClient = GetClientRect();

    // uint32_t prevColor = gc.GetColor();
    // gc.SetColor(0xFFFFFFFF);
    // gc.DrawRectangle(rcClient, true);
    // gc.SetColor(prevColor);

    constexpr auto PI = std::numbers::pi_v<float>;
    if (true) {
        int segments = m_spinner.GetCount();

        float radius = 100.0f;
        float cx = 200.0f;
        float cy = 200.0f;

        float step = (2.0f * PI) / static_cast<float>(segments);

        // Первая точка
        float prevX = cx + std::cosf(0) * radius;
        float prevY = cy + std::sinf(0) * radius;

        for (size_t i = 1; i <= segments; ++i) {

            float angle = step * i;

            int x = cx + std::cosf(angle) * radius;
            int y = cy + std::sinf(angle) * radius;

            // Соединяем соседние точки линиями
            gc.DrawLine(static_cast<int>(prevX), static_cast<int>(prevY), static_cast<int>(x), static_cast<int>(y));

            prevX = x;
            prevY = y;
        }
    }

    // DrawGraph(gc, m_points, m_edges);
}

GFX_INLINE void panitent::AppFrame::OnNcMouseMove(int x, int y) {
    gfx::ui::Widget::OnNcMouseMove(x, y);

}

GFX_INLINE void panitent::AppFrame::OnNcMouseDown(int x, int y) {
    gfx::ui::Widget::OnNcMouseDown(x, y);
}

GFX_INLINE void panitent::AppFrame::OnNcMouseUp(int x, int y) {
    gfx::ui::Widget::OnNcMouseUp(x, y);
}

GFX_INLINE void panitent::AppFrame::UpdateLayout() {
    using namespace gfx::ui;

    // m_spinner.SetWidgetSize(100, 30);
    // EnvBase::SetWidgetPos(m_spinner.GetHandle(), 0, 0);
    //
    // m_btnGo.SetWidgetSize(100, 30);
    // EnvBase::SetWidgetPos(m_btnGo.GetHandle(), 0, 30);

    auto rcClient = GetClientRect();

    gfx::math::Rect rcButton{};
    rcButton.x2 = 24;
    rcButton.y2 = 24;
}
