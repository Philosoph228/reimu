#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp> // Using EnvBase

GFX_INLINE gfx::ui::WidgetImpl* AppFrame::Create(gfx::ui::WidgetImpl* hParent) {
    using namespace gfx::ui;

    WidgetImpl* hAppFrame = Widget::Create(hParent);

    m_edit.Create(nullptr);
    m_edit.SetParent(hAppFrame);
    m_edit.SetText("/mnt/share/panitent-1.1.0/panitent/");

    // m_spinner.Create(nullptr);
    // m_spinner.SetParent(hAppFrame);

    m_btnBack.Create(nullptr);
    m_btnBack.SetParent(hAppFrame);
    m_btnBack.SetText("<");

    m_btnForward.Create(nullptr);
    m_btnForward.SetParent(hAppFrame);
    m_btnForward.SetText(">");

    m_btnGo.Create(nullptr);
    m_btnGo.SetParent(hAppFrame);
    m_btnGo.SetText("Go!");

    auto rcFrame = GetClientRect();

    m_listView.Create(nullptr);
    m_listView.SetParent(hAppFrame);

    // m_spinner.Show(true);
    m_btnBack.Show(true);
    m_btnForward.Show(true);
    m_edit.Show(true);
    m_btnGo.Show(true);
    m_listView.Show(true);

    m_menu->AddItem(Menu::MenuItem::Fold, "File", m_menuFile);
    m_menu->AddItem(Menu::MenuItem::Separator);
    m_menu->AddItem(Menu::MenuItem::Label, "View");
    m_menu->AddItem(Menu::MenuItem::Label, "Help");
    SetMenu(m_menu);

    return hAppFrame;
}

GFX_INLINE void AppFrame::OnCreate() {
    SetText("Explorer");
}

GFX_INLINE void AppFrame::OnCommand(void* wParam, void* lParam) {
    Invalidate();
}

GFX_INLINE void AppFrame::OnSize(int newWidth, int newHeight) {
    UpdateLayout();
}

GFX_INLINE void AppFrame::PreCreate(gfx::ui::WidgetCreateStruct& wcs) {
    wcs.style = gfx::ui::WidgetStyle::OverlappedWindow;
}

GFX_INLINE void AppFrame::OnPaint(gfx::GraphicsContext& gc) {

    Widget::OnPaint(gc);
    gfx::math::Rect rcClient = GetClientRect();
}

GFX_INLINE void AppFrame::UpdateLayout() {
    using namespace gfx::ui;

    // m_btnGo.SetWidgetSize(100, 30);
    // EnvBase::SetWidgetPos(m_btnGo.GetHandle(), 0, 30);

    auto rcClient = GetClientRect();

    gfx::math::Rect rcButton{};
    rcButton.x2 = 24;
    rcButton.y2 = 24;

    EnvBase::SetWidgetPos(m_btnBack.GetHandle(), rcButton.x1, rcButton.y1);
    m_btnBack.SetWidgetSize(rcButton.Width(), rcButton.Height());

    rcButton.Translate(24, 0);
    EnvBase::SetWidgetPos(m_btnForward.GetHandle(), rcButton.x1, rcButton.y1);
    m_btnForward.SetWidgetSize(rcButton.Width(), rcButton.Height());

    rcButton.Translate(24, 0);
    rcButton.x2 = rcClient.x2;
    rcButton.x2 -= 50;
    EnvBase::SetWidgetPos(m_edit.GetHandle(), rcButton.x1, rcButton.y1);
    m_edit.SetWidgetSize(rcButton.Width(), rcButton.Height());

    EnvBase::SetWidgetPos(m_btnGo.GetHandle(), rcClient.Width() - 50, 0);
    m_btnGo.SetWidgetSize(50, 24);

    m_listView.SetWidgetSize(rcClient.Width(), rcClient.Height() - 24);
    EnvBase::SetWidgetPos(m_listView.GetHandle(), 0, 24);
}
