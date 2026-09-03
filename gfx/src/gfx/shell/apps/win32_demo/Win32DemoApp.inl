#pragma once

#include <gfx/GraphicsContext.hpp>
#include <gfx/ui/EnvBase.hpp>
#include <samples/win32_demo/Win32Demo.hpp>

#include <algorithm>
#include <string>
#include <string_view>

namespace gfx::shell::apps::win32_demo {

namespace detail {

GFX_INLINE std::string Narrow(std::wstring_view value)
{
	std::string result;
	result.reserve(value.size());
	for (wchar_t character : value) {
		result.push_back(character >= 32 && character <= 126
			? static_cast<char>(character) : '?');
	}
	return result;
}

GFX_INLINE gfx::math::Rect ToRect(const RECT& rect)
{
	return {rect.left, rect.top, rect.right, rect.bottom};
}

GFX_INLINE bool IsClass(const std::wstring& value, const wchar_t* expected)
{
	return _wcsicmp(value.c_str(), expected) == 0;
}

} // namespace detail

GFX_INLINE void DemoHostWindow::PreCreate(gfx::ui::WidgetCreateStruct& create)
{
	create.style = gfx::ui::WidgetStyle::OverlappedWindow;
}

GFX_INLINE void DemoHostWindow::OnCreate()
{
	SetText("Shared Win32 API Demo - projected into gfx");
	gfx::ui::Widget::OnCreate();
}

GFX_INLINE void DemoHostWindow::EnsureDemo(int width, int height)
{
	if (width <= 0 || height <= 0) return;
	if (!m_vm) m_vm = std::make_unique<gfx::GfxVM>();
	if (!m_context) {
		m_context = std::make_unique<gfx::win32emu::VirtualWin32Context>(*m_vm);
	}
	gfx::win32emu::ScopedVirtualWin32Context activate(*m_context);
	if (!m_demoWindow) {
		m_demoWindow = CreateWin32DemoWindow(0, 0, width, height);
		if (m_demoWindow) (void)gfx::win32emu::ShowWindow(m_demoWindow, SW_SHOW);
	}
	else {
		(void)gfx::win32emu::MoveWindow(m_demoWindow, 0, 0, width, height, TRUE);
	}
}

GFX_INLINE void DemoHostWindow::OnDestroy()
{
	if (m_ownsOuterCapture) {
		gfx::ui::EnvBase::ReleaseCapture();
		m_ownsOuterCapture = false;
	}
	if (m_context && m_demoWindow) {
		gfx::win32emu::ScopedVirtualWin32Context activate(*m_context);
		(void)gfx::win32emu::DestroyWindow(m_demoWindow);
	}
	m_demoWindow = nullptr;
	m_context.reset();
	m_vm.reset();
	gfx::ui::Widget::OnDestroy();
}

GFX_INLINE void DemoHostWindow::OnSize(int width, int height)
{
	gfx::ui::Widget::OnSize(width, height);
	EnsureDemo(width, height);
	Invalidate();
}

GFX_INLINE void DemoHostWindow::SynchronizeCapture()
{
	const bool needsCapture = m_vm && m_vm->CaptureWindow() != 0;
	if (needsCapture && !m_ownsOuterCapture) {
		m_ownsOuterCapture = gfx::ui::EnvBase::SetCapture(GetHandle());
	}
	else if (!needsCapture && m_ownsOuterCapture) {
		gfx::ui::EnvBase::ReleaseCapture();
		m_ownsOuterCapture = false;
	}
}

GFX_INLINE void DemoHostWindow::SendPointer(gfx::GfxVM::PointerEventType type, int x, int y)
{
	const gfx::math::Rect client = GetClientRect();
	EnsureDemo(client.Width(), client.Height());
	if (!m_vm || !m_context) return;
	gfx::win32emu::ScopedVirtualWin32Context activate(*m_context);
	(void)m_vm->SendPointer(type, {static_cast<double>(x), static_cast<double>(y)});
	SynchronizeCapture();
	Invalidate();
}

GFX_INLINE void DemoHostWindow::SendKey(
	gfx::GfxVM::KeyEventType type,
	const gfx::ui::KeyEvent& event)
{
	if (!m_vm || !m_context) return;
	gfx::win32emu::ScopedVirtualWin32Context activate(*m_context);
	(void)m_vm->SendKey({type, event.virtualKey, event.shift, event.ctrl, event.alt});
	SynchronizeCapture();
	Invalidate();
}

GFX_INLINE void DemoHostWindow::OnMouseDown(int x, int y)
{
	SendPointer(gfx::GfxVM::PointerEventType::Down, x, y);
}

GFX_INLINE void DemoHostWindow::OnMouseMove(int x, int y)
{
	SendPointer(gfx::GfxVM::PointerEventType::Move, x, y);
}

GFX_INLINE void DemoHostWindow::OnMouseUp(int x, int y)
{
	SendPointer(gfx::GfxVM::PointerEventType::Up, x, y);
}

GFX_INLINE void DemoHostWindow::OnKeyDown(const gfx::ui::KeyEvent& event)
{
	SendKey(gfx::GfxVM::KeyEventType::Down, event);
}

GFX_INLINE void DemoHostWindow::OnKeyUp(const gfx::ui::KeyEvent& event)
{
	SendKey(gfx::GfxVM::KeyEventType::Up, event);
}

GFX_INLINE void DemoHostWindow::OnGetMinMaxInfo(gfx::ui::MinMaxInfo& info)
{
	info.minTrackWidth = 420;
	info.minTrackHeight = 260;
}

GFX_INLINE void DemoHostWindow::OnPaint(gfx::GraphicsContext& graphics)
{
	const gfx::math::Rect client = GetClientRect();
	EnsureDemo(client.Width(), client.Height());
	graphics.SetColor(0xD4D0C8FF);
	graphics.DrawRectangle(client, true);
	if (!m_context) return;

	const auto windows = m_context->Snapshot();
	for (const gfx::win32emu::VirtualWindowSnapshot& window : windows) {
		if (!window.visible || window.handle == m_demoWindow) continue;
		gfx::math::Rect bounds = detail::ToRect(window.bounds);
		if (detail::IsClass(window.className, L"STATIC")) {
			graphics.SetColor(0x000000FF);
			graphics.TextOut(bounds.x1, bounds.y1 + 7, detail::Narrow(window.text));
			continue;
		}
		if (detail::IsClass(window.className, L"BUTTON")) {
			graphics.SetColor(window.captured ? 0xB8B5AFFF : 0xD4D0C8FF);
			graphics.DrawRectangle(bounds, true);
			graphics.SetColor(window.focused ? 0x000080FF : 0x404040FF);
			graphics.DrawRectangle(bounds, false);
			gfx::math::Rect inner = bounds;
			inner.Inflate(-1, -1);
			graphics.SetColor(window.captured ? 0x808080FF : 0xFFFFFFFF);
			graphics.DrawLine(inner.x1, inner.y1, inner.x2, inner.y1);
			graphics.DrawLine(inner.x1, inner.y1, inner.x1, inner.y2);
			const std::string text = detail::Narrow(window.text);
			const auto metrics = graphics.GetStringMetrics(text);
			graphics.SetColor(0x000000FF);
			graphics.TextOut(
				bounds.x1 + (bounds.Width() - metrics.width) / 2 + (window.captured ? 1 : 0),
				bounds.y1 + (bounds.Height() - metrics.height) / 2 + (window.captured ? 1 : 0),
				text);
		}
	}
}

GFX_INLINE Win32DemoApp::Win32DemoApp()
{
	m_window.Create(nullptr);
	m_window.SetWidgetPos(210, 150);
	m_window.SetWidgetSize(640, 360);
	m_window.Show(true);
}

} // namespace gfx::shell::apps::win32_demo
