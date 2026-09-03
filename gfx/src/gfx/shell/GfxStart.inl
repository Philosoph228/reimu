#include "precomp.hpp"

#include "GfxStart.hpp"

#include <gfx/shell/accessories/notepad/NotepadApp.hpp>
#ifdef GFX_ENABLE_NATSU_DOCK_LAB
#include <gfx/shell/apps/natsu_dock/NatsuDockApp.hpp>
#endif
#ifdef GFX_ENABLE_WIN32_DEMO
#include <gfx/shell/apps/win32_demo/Win32DemoApp.hpp>
#endif

GFX_INLINE void gfx::shell::GfxStart::OnCreate() {
    m_startItems.emplace_back("Help", 101);
    m_startItems.emplace_back("Panit.ent", 102);
    m_startItems.emplace_back("Notepad", 103);
#ifdef GFX_ENABLE_NATSU_DOCK_LAB
	m_startItems.emplace_back("Natsu Dock Lab", 104);
#endif
#ifdef GFX_ENABLE_WIN32_DEMO
	m_startItems.emplace_back("Shared Win32 Demo", 105);
#endif
}

GFX_INLINE void gfx::shell::GfxStart::OnDestroy() {
    m_startItems.clear();
    Widget::OnDestroy();
}

GFX_INLINE void gfx::shell::GfxStart::OnPaint(gfx::GraphicsContext& gc) {
    MeasureStartItems();
    Widget::OnPaint(gc);

    gfx::math::Rect rcClient = GetClientRect();

    // Draw background
    // uint32_t prevColor = gc.GetColor();
    // gc.SetColor(0xFFFFFFFF);
    // gc.DrawRectangle(rcClient, true);
    // gc.SetColor(prevColor);

    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0x000000FF);

    int n = 0;
    for (auto& startItem : m_startItems) {

        uint32_t prevColor;

        // Draw hover highlight
        if (n == m_hoverIdx) {
            prevColor = gc.GetColor();
            gc.SetColor(0x000088FF);
            gc.DrawRectangle(startItem.m_rc, true);
            gc.SetColor(prevColor);
        }

        // Draw icon
        gfx::math::Rect rcIcon = startItem.m_rc;
        rcIcon.x2 = rcIcon.x1 + 32;
        rcIcon.y2 = rcIcon.y1 + 32;
        rcIcon.Translate(4, (startItem.m_rc.Height() - rcIcon.Height()) / 2);
        gc.DrawRectangle(rcIcon, true);

        // Draw text label
        std::string text = startItem.m_label;
        auto textSize = gc.GetStringMetrics(text);
        int x = rcIcon.x2 + 8;
        int y = startItem.m_rc.y1 + (startItem.m_rc.Height() - textSize.height) / 2;

        if (n == m_hoverIdx) {
            prevColor = gc.GetColor();
            gc.SetColor(0xFFFFFFFF);
        }

        gc.TextOut(x, y, startItem.m_label);

        if (n == m_hoverIdx) {
            gc.SetColor(prevColor);
        }

        ++n;
    }
    gc.SetColor(prevColor);
}

GFX_INLINE void gfx::shell::GfxStart::OnCommand(void* wParam, void* lParam) {

    int32_t commandId = static_cast<int32_t>(gfx::ui::GfxHiWord(lParam));
    switch (commandId) {
    case 101:
        MessageBox(nullptr, L"Help", nullptr, MB_OK);
        gfx::ui::EnvBase::DestroyWidget(m_hwnd);
        break;

    case 102:
        gfx::ui::EnvBase::RunApp(std::make_unique<panitent::PanitentApp>());
        gfx::ui::EnvBase::DestroyWidget(m_hwnd);
        break;

    case 103:
        gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::accessories::notepad::NotepadApp>());
        gfx::ui::EnvBase::DestroyWidget(m_hwnd);
        break;

#ifdef GFX_ENABLE_NATSU_DOCK_LAB
	case 104:
		gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::apps::natsu_dock::NatsuDockApp>());
		gfx::ui::EnvBase::DestroyWidget(m_hwnd);
		break;
#endif
#ifdef GFX_ENABLE_WIN32_DEMO
	case 105:
		gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::apps::win32_demo::Win32DemoApp>());
		gfx::ui::EnvBase::DestroyWidget(m_hwnd);
		break;
#endif
    }


}

GFX_INLINE void gfx::shell::GfxStart::OnMouseDown(int x, int y) {
    m_hoverIdx = ItemHitTest(x, y);
    if (m_hoverIdx >= 0) {
        int commandId = m_startItems[m_hoverIdx].m_commandId;
        gfx::ui::EnvBase::SendMessage(m_hwnd, gfx::ui::WidgetMessage::Command, nullptr,
            gfx::ui::GfxMakeLParam(0, commandId));
    }
}

GFX_INLINE void gfx::shell::GfxStart::OnMouseMove(int xLocal, int yLocal) {
    m_hoverIdx = ItemHitTest(xLocal, yLocal);
    Invalidate();
}

GFX_INLINE void gfx::shell::GfxStart::MeasureStartItems() {
    auto rcClient = GetClientRect();
    auto rcItem = rcClient;
    rcItem.y2 = START_ITEM_HEIGHT;

    for (auto& startItem : m_startItems) {
        startItem.m_rc = rcItem;
        rcItem.Translate(gfx::math::Vec2(0, START_ITEM_HEIGHT));
    }
}

GFX_INLINE int gfx::shell::GfxStart::ItemHitTest(int x, int y) {
    int n = 0;
    for (const auto& startItem : m_startItems) {
        if (startItem.m_rc.IsPointIn(gfx::math::Point(x, y))) {
            return n;
        }
        ++n;
    }

    return -1;
}
