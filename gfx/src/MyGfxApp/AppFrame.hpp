#pragma once

#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

#include <gfx/ui/widgets/Button2.hpp>
#include <gfx/ui/widgets/GfxEdit.hpp>
#include <gfx/ui/widgets/GfxListView.hpp>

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

    gfx::ui::widgets::Button2 m_btnGo;
    gfx::ui::widgets::Button2 m_btnBack;
    gfx::ui::widgets::Button2 m_btnForward;
    gfx::ui::widgets::GfxListView m_listView;
    gfx::ui::widgets::GfxEdit m_edit;

    std::shared_ptr<gfx::ui::Menu> m_menu = std::make_shared<gfx::ui::Menu>();
    std::shared_ptr<gfx::ui::Menu> m_menuFile = std::make_shared<gfx::ui::Menu>();

private:
    void UpdateLayout();
};

#include "AppFrame.inl"
