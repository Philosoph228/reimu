#pragma once

#include <gfx/App.hpp>
#include <gfx/GfxVM.hpp>
#include <gfx/ui/Widget.hpp>
#include <gfx/win32emu/VirtualUser32.hpp>

#include <memory>

namespace gfx::shell::apps::win32_demo {

class DemoHostWindow final : public gfx::ui::Widget {
public:
	DemoHostWindow() = default;
	~DemoHostWindow() override = default;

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
	void EnsureDemo(int width, int height);
	void SendPointer(gfx::GfxVM::PointerEventType type, int x, int y);
	void SendKey(gfx::GfxVM::KeyEventType type, const gfx::ui::KeyEvent& event);
	void SynchronizeCapture();

	std::unique_ptr<gfx::GfxVM> m_vm;
	std::unique_ptr<gfx::win32emu::VirtualWin32Context> m_context;
	HWND m_demoWindow = nullptr;
	bool m_ownsOuterCapture = false;
};

class Win32DemoApp final : public gfx::GfxAppBase {
public:
	Win32DemoApp();
	~Win32DemoApp() override = default;

private:
	DemoHostWindow m_window;
};

} // namespace gfx::shell::apps::win32_demo

#include <gfx/shell/apps/win32_demo/Win32DemoApp.inl>
