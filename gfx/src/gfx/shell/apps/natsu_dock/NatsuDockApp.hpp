#pragma once

#include <gfx/App.hpp>
#include <gfx/GfxVM.hpp>
#include <gfx/dock/NatsuDockSandbox.hpp>
#include <gfx/ui/Widget.hpp>

#include <memory>

namespace gfx::shell::apps::natsu_dock {

class DockWindow final : public gfx::ui::Widget {
public:
	DockWindow() = default;
	~DockWindow() override = default;

	void PreCreate(gfx::ui::WidgetCreateStruct& create) override;
	void OnCreate() override;
	void OnDestroy() override;
	void OnSize(int width, int height) override;
	void OnPaint(gfx::GraphicsContext& context) override;
	void OnMouseDown(int x, int y) override;
	void OnMouseMove(int x, int y) override;
	void OnMouseUp(int x, int y) override;
	void OnKeyDown(const gfx::ui::KeyEvent& event) override;
	void OnKeyUp(const gfx::ui::KeyEvent& event) override;
	void OnGetMinMaxInfo(gfx::ui::MinMaxInfo& info) override;

private:
	void ResetSandbox();
	void EnsureSandbox();
	void SynchronizeOuterCapture();
	void SendPointer(gfx::GfxVM::PointerEventType type, int x, int y);
	void SendKey(gfx::GfxVM::KeyEventType type, const gfx::ui::KeyEvent& event);
	void DrawSite(
		gfx::GraphicsContext& context,
		const natsu::dock::DockNode* root,
		const natsu::dock::DockRectDip& bounds,
		bool floating);
	void DrawPane(
		gfx::GraphicsContext& context,
		const natsu::dock::DockNode& pane,
		const natsu::dock::DockPaneGeometry& geometry);

	std::unique_ptr<gfx::GfxVM> m_vm;
	std::unique_ptr<gfx::dock::NatsuDockSandbox> m_sandbox;
	bool m_ownsOuterCapture = false;
};

class NatsuDockApp final : public gfx::GfxAppBase {
public:
	NatsuDockApp();
	~NatsuDockApp() override = default;

private:
	DockWindow m_window;
};

} // namespace gfx::shell::apps::natsu_dock

#include <gfx/shell/apps/natsu_dock/NatsuDockApp.inl>
