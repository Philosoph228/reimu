#pragma once

#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

#include <gfx/ui/widgets/GfxEdit.hpp>

namespace gfx::shell::accessories::notepad {

class AppFrame : public gfx::ui::Widget {
public:
    AppFrame() = default;
    ~AppFrame() override = default;

    gfx::ui::WidgetImpl* Create(gfx::ui::WidgetImpl* hParent) override;
    void OnCreate() override;
    void OnCommand(void* wParam, void* lParam) override;
    void OnSize(int newWidth, int newHeight) override;
    void PreCreate(gfx::ui::WidgetCreateStruct& wcs) override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnNcMouseMove(int x, int y) override;
    void OnNcMouseDown(int x, int y) override;
    void OnNcMouseUp(int x, int y) override;

private:
    void UpdateLayout();

    gfx::ui::widgets::GfxEdit m_editor;
};

} // namespace gfx::shell::accessories::notepad

#include "AppFrame.inl"
