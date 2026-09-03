#pragma once

#include <gfx/GraphicsContext.hpp>
#include <gfx/dock/NatsuDockScenario.hpp>
#include <gfx/ui/EnvBase.hpp>

#include <common/DockLayoutEngine.hpp>
#include <common/DockModel.hpp>

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>

namespace gfx::shell::apps::natsu_dock {

namespace detail {

GFX_INLINE gfx::math::Rect ToRect(const natsu::dock::DockRectDip& value)
{
	return gfx::math::Rect::FromPosSize(
		static_cast<int>(value.x),
		static_cast<int>(value.y),
		std::max(0, static_cast<int>(value.width)),
		std::max(0, static_cast<int>(value.height)));
}

GFX_INLINE std::string NarrowAscii(std::wstring_view value)
{
	std::string result;
	result.reserve(value.size());
	for (const wchar_t character : value) {
		result.push_back(character >= 32 && character <= 126
			? static_cast<char>(character) : '?');
	}
	return result;
}

} // namespace detail

GFX_INLINE void DockWindow::PreCreate(gfx::ui::WidgetCreateStruct& create)
{
	create.style = gfx::ui::WidgetStyle::OverlappedWindow;
}

GFX_INLINE void DockWindow::OnCreate()
{
	SetText("Natsu Dock Lab - virtual application");
	gfx::ui::Widget::OnCreate();
}

GFX_INLINE void DockWindow::OnDestroy()
{
	if (m_ownsOuterCapture) {
		gfx::ui::EnvBase::ReleaseCapture();
		m_ownsOuterCapture = false;
	}
	m_sandbox.reset();
	m_vm.reset();
	gfx::ui::Widget::OnDestroy();
}

GFX_INLINE void DockWindow::OnSize(int width, int height)
{
	gfx::ui::Widget::OnSize(width, height);
	if (width <= 0 || height <= 0) return;
	EnsureSandbox();
	if (m_sandbox) {
		m_sandbox->SetSiteBounds({
			0.0, 0.0,
			static_cast<double>(width),
			static_cast<double>(std::max(1, height - 18))
		});
	}
	Invalidate();
}

GFX_INLINE void DockWindow::ResetSandbox()
{
	if (m_ownsOuterCapture) {
		gfx::ui::EnvBase::ReleaseCapture();
		m_ownsOuterCapture = false;
	}
	m_sandbox.reset();
	m_vm = std::make_unique<gfx::GfxVM>();
	const gfx::math::Rect client = GetClientRect();
	m_sandbox = std::make_unique<gfx::dock::NatsuDockSandbox>(
		*m_vm,
		gfx::dock::MakeVisualStudioScenario(),
		gfx::dock::MakeVisualStudioScenarioPolicies(),
		gfx::GfxVM::Rect{
			0.0, 0.0,
			static_cast<double>(std::max(1, client.Width())),
			static_cast<double>(std::max(1, client.Height() - 18))
		});
}

GFX_INLINE void DockWindow::EnsureSandbox()
{
	if (!m_sandbox) ResetSandbox();
}

GFX_INLINE void DockWindow::SynchronizeOuterCapture()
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

GFX_INLINE void DockWindow::SendPointer(gfx::GfxVM::PointerEventType type, int x, int y)
{
	EnsureSandbox();
	if (!m_vm) return;
	(void)m_vm->SendPointer(type, {
		static_cast<double>(x), static_cast<double>(y)
	});
	SynchronizeOuterCapture();
	Invalidate();
}

GFX_INLINE void DockWindow::SendKey(
	gfx::GfxVM::KeyEventType type,
	const gfx::ui::KeyEvent& event)
{
	EnsureSandbox();
	if (!m_vm) return;
	(void)m_vm->SendKey({
		type,
		event.virtualKey,
		event.shift,
		event.ctrl,
		event.alt
	});
	SynchronizeOuterCapture();
	Invalidate();
}

GFX_INLINE void DockWindow::OnMouseDown(int x, int y)
{
	SendPointer(gfx::GfxVM::PointerEventType::Down, x, y);
}

GFX_INLINE void DockWindow::OnMouseMove(int x, int y)
{
	SendPointer(gfx::GfxVM::PointerEventType::Move, x, y);
}

GFX_INLINE void DockWindow::OnMouseUp(int x, int y)
{
	SendPointer(gfx::GfxVM::PointerEventType::Up, x, y);
}

GFX_INLINE void DockWindow::OnKeyDown(const gfx::ui::KeyEvent& event)
{
	if (event.virtualKey == 0x74) { // F5
		ResetSandbox();
		Invalidate();
		return;
	}
	SendKey(gfx::GfxVM::KeyEventType::Down, event);
}

GFX_INLINE void DockWindow::OnKeyUp(const gfx::ui::KeyEvent& event)
{
	SendKey(gfx::GfxVM::KeyEventType::Up, event);
}

GFX_INLINE void DockWindow::OnGetMinMaxInfo(gfx::ui::MinMaxInfo& info)
{
	info.minTrackWidth = 520;
	info.minTrackHeight = 360;
}

GFX_INLINE void DockWindow::DrawPane(
	gfx::GraphicsContext& context,
	const natsu::dock::DockNode& pane,
	const natsu::dock::DockPaneGeometry& geometry)
{
	using namespace natsu::dock;
	const bool document = pane.paneKind == DockPaneMode::DocumentWell;
	const gfx::math::Rect outer = detail::ToRect(geometry.bounds);
	const gfx::math::Rect content = detail::ToRect(geometry.contentBounds);
	context.SetColor(0x35383EFF);
	context.DrawRectangle(outer, true);
	context.SetColor(document ? 0x1E1E1EFF : 0x252526FF);
	context.DrawRectangle(content, true);
	context.SetColor(0x4E5259FF);
	context.DrawRectangle(outer, false);

	if (!document) {
		const gfx::math::Rect caption = detail::ToRect(geometry.captionBounds);
		context.DrawRectangleGradient(caption, 0x2C5D91FF, 0x3D7DBDFF, false);
		context.SetColor(0xFFFFFFFF);
		context.TextOut(caption.x1 + 6, caption.y1 + 7, detail::NarrowAscii(pane.activeContent));
	}

	const DockTabStripGeometry tabs = DockLayoutEngine::ComputeTabs(
		pane,
		geometry.tabStripBounds,
		{},
		[](std::wstring_view value) { return 7.0 * static_cast<double>(value.size()); });
	for (const DockTabGeometry& tab : tabs.visibleTabs) {
		const gfx::math::Rect tabRect = detail::ToRect(tab.bounds);
		context.SetColor(tab.active ? 0x3F3F46FF : 0x2A2A2DFF);
		context.DrawRectangle(tabRect, true);
		if (tab.active) {
			context.SetColor(0x007ACCFF);
			context.DrawRectangle(tabRect, false);
		}
		context.SetColor(tab.active ? 0xFFFFFFFF : 0xCDCDCDFF);
		context.TextOut(tabRect.x1 + 6, tabRect.y1 + 8, detail::NarrowAscii(tab.contentId));
	}

	context.SetColor(0xAAAAAFFF);
	context.TextOut(
		content.x1 + 14,
		content.y1 + 14,
		detail::NarrowAscii(pane.activeContent.empty()
			? std::wstring_view(L"Empty DocumentWell")
			: std::wstring_view(pane.activeContent)));
}

GFX_INLINE void DockWindow::DrawSite(
	gfx::GraphicsContext& context,
	const natsu::dock::DockNode* root,
	const natsu::dock::DockRectDip& bounds,
	bool floating)
{
	using namespace natsu::dock;
	if (!root || !m_sandbox) return;
	if (floating) {
		gfx::math::Rect shadow = detail::ToRect(bounds);
		shadow.Translate(5, 5);
		context.SetColor(0x101010FF);
		context.DrawRectangle(shadow, true);
		context.SetColor(0x007ACCFF);
		context.DrawRectangle(detail::ToRect(bounds), false);
	}
	const DockLayoutGeometry geometry = DockLayoutEngine::Compute(root, bounds);
	for (const auto& [paneId, paneGeometry] : geometry.panes) {
		const DockNode* pane = DockLayoutModel::FindNode(m_sandbox->Workspace().Layout(), paneId);
		if (pane) DrawPane(context, *pane, paneGeometry);
	}
	for (const DockSplitterGeometry& splitter : geometry.splitters) {
		context.SetColor(0x181819FF);
		context.DrawRectangle(detail::ToRect(splitter.bounds), true);
	}
}

GFX_INLINE void DockWindow::OnPaint(gfx::GraphicsContext& context)
{
	EnsureSandbox();
	const gfx::math::Rect client = GetClientRect();
	context.SetColor(0x181819FF);
	context.DrawRectangle(client, true);
	if (!m_sandbox || !m_vm) return;

	const natsu::dock::DockLayoutSnapshot& layout = m_sandbox->Workspace().Layout();
	const gfx::GfxVM::Rect site = m_sandbox->SiteBounds();
	DrawSite(context, layout.root.get(), {
		site.x, site.y, site.width, site.height
	}, false);
	for (const natsu::dock::DockFloatingWindowState& floating : layout.floatingWindows) {
		DrawSite(context, floating.root.get(), floating.bounds, true);
	}

	if (const auto& candidate = m_sandbox->VisibleDropCandidate()) {
		const gfx::math::Rect preview = detail::ToRect(candidate->previewBounds);
		context.SetColor(0x00AAFFFF);
		context.DrawRectangle(preview, false);
		const int centerX = (preview.x1 + preview.x2) / 2;
		const int centerY = (preview.y1 + preview.y2) / 2;
		const gfx::math::Rect guide = gfx::math::Rect::FromPosSize(centerX - 20, centerY - 20, 40, 40);
		context.SetColor(0x34495EFF);
		context.DrawRectangle(guide, true);
		context.SetColor(0x00AAFFFF);
		context.DrawRectangle(guide, false);
	}

	const gfx::math::Rect status = gfx::math::Rect::FromPosSize(
		0, std::max(0, client.Height() - 18), client.Width(), 18);
	context.SetColor(0x007ACCFF);
	context.DrawRectangle(status, true);
	context.SetColor(0xFFFFFFFF);
	context.TextOut(
		status.x1 + 5,
		status.y1 + 5,
		"Active: " + detail::NarrowAscii(layout.activeContent) +
		"  Capture: " + std::to_string(m_vm->CaptureWindow()) +
		"  Floating: " + std::to_string(layout.floatingWindows.size()) +
		"  F5 reset / Ctrl float / Esc cancel");
}

GFX_INLINE NatsuDockApp::NatsuDockApp()
{
	m_window.Create(nullptr);
	m_window.SetWidgetPos(54, 38);
	m_window.SetWidgetSize(1080, 690);
	m_window.Show(true);
}

} // namespace gfx::shell::apps::natsu_dock
