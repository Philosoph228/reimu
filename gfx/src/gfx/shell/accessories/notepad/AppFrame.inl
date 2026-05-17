#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp> // Using EnvBase
#include <gfx/ui/Widget.hpp>

GFX_INLINE gfx::ui::WidgetImpl* gfx::shell::accessories::notepad::AppFrame::Create(gfx::ui::WidgetImpl* hParent) {
    using namespace gfx::ui;

    WidgetImpl* hAppFrame = Widget::Create(hParent);

    m_editor.Create(hAppFrame);
    m_editor.SetEditStyle(widgets::GfxEditStyle::Multiline);
    m_editor.SetText("");
    m_editor.Show(true);
    EnvBase::SetFocus(m_editor.GetHandle());

    return hAppFrame;
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnCreate() {
    SetText("Untitled - Notepad");
    gfx::ui::Widget::OnCreate();
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnCommand(void* wParam, void* lParam) {
    gfx::ui::Widget::OnCommand(wParam, lParam);
    Invalidate();
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnSize(int newWidth, int newHeight) {
    gfx::ui::Widget::OnSize(newWidth, newHeight);
    UpdateLayout();
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::PreCreate(gfx::ui::WidgetCreateStruct& wcs) {
    wcs.style = gfx::ui::WidgetStyle::Overlapped;
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnPaint(gfx::GraphicsContext& gc) {
    gfx::ui::Widget::OnPaint(gc);
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnNcMouseMove(int x, int y) {
    gfx::ui::Widget::OnNcMouseMove(x, y);
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnNcMouseDown(int x, int y) {
    gfx::ui::Widget::OnNcMouseDown(x, y);
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::OnNcMouseUp(int x, int y) {
    gfx::ui::Widget::OnNcMouseUp(x, y);
}

GFX_INLINE void gfx::shell::accessories::notepad::AppFrame::UpdateLayout() {
    auto rcClient = GetClientRect();

    m_editor.SetWidgetSize(rcClient.Width(), rcClient.Height());
    m_editor.SetWidgetPos(0, 0);
}
