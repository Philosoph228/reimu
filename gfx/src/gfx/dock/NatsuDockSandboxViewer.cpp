#include <gfx/GfxVM.hpp>
#include <gfx/dock/NatsuDockSandbox.hpp>
#include <gfx/dock/NatsuDockScenario.hpp>

#include <common/DockLayoutEngine.hpp>
#include <common/DockModel.hpp>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace natsu::dock;

constexpr int kHeaderHeight = 42;
constexpr int kStatusHeight = 26;
constexpr int kSiteMargin = 14;

RECT ToRect(const DockRectDip& value)
{
	return {
		static_cast<LONG>(value.x),
		static_cast<LONG>(value.y),
		static_cast<LONG>(value.x + value.width),
		static_cast<LONG>(value.y + value.height)
	};
}

RECT ToRect(const gfx::GfxVM::Rect& value)
{
	return {
		static_cast<LONG>(value.x),
		static_cast<LONG>(value.y),
		static_cast<LONG>(value.x + value.width),
		static_cast<LONG>(value.y + value.height)
	};
}

void Fill(HDC dc, const RECT& rect, COLORREF color)
{
	const HBRUSH brush = ::CreateSolidBrush(color);
	::FillRect(dc, &rect, brush);
	::DeleteObject(brush);
}

void Frame(HDC dc, const RECT& rect, COLORREF color)
{
	const HBRUSH brush = ::CreateSolidBrush(color);
	::FrameRect(dc, &rect, brush);
	::DeleteObject(brush);
}

void Text(HDC dc, std::wstring_view value, RECT rect, COLORREF color, UINT format)
{
	::SetBkMode(dc, TRANSPARENT);
	::SetTextColor(dc, color);
	std::wstring copy(value);
	::DrawTextW(dc, copy.data(), static_cast<int>(copy.size()), &rect, format);
}

class SandboxViewer final {
public:
	explicit SandboxViewer(HINSTANCE instance)
		: m_instance(instance)
	{
	}

	int Run(int showCommand)
	{
		WNDCLASSEXW windowClass{ sizeof(windowClass) };
		windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
		windowClass.lpfnWndProc = &SandboxViewer::WindowProc;
		windowClass.hInstance = m_instance;
		windowClass.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
		windowClass.hbrBackground = nullptr;
		windowClass.lpszClassName = L"GfxNatsuDockSandboxViewer";
		if (!::RegisterClassExW(&windowClass) && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
			return 1;
		}

		m_window = ::CreateWindowExW(
			0,
			windowClass.lpszClassName,
			L"GfxVM — Natsu docking sandbox (one HWND, virtual desktop inside)",
			WS_OVERLAPPEDWINDOW,
			CW_USEDEFAULT,
			CW_USEDEFAULT,
			1280,
			820,
			nullptr,
			nullptr,
			m_instance,
			this);
		if (!m_window) return 2;
		::ShowWindow(m_window, showCommand);
		::UpdateWindow(m_window);

		MSG message{};
		while (::GetMessageW(&message, nullptr, 0, 0) > 0) {
			::TranslateMessage(&message);
			::DispatchMessageW(&message);
		}
		return static_cast<int>(message.wParam);
	}

private:
	static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		SandboxViewer* self = reinterpret_cast<SandboxViewer*>(
			::GetWindowLongPtrW(window, GWLP_USERDATA));
		if (message == WM_NCCREATE) {
			const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
			self = static_cast<SandboxViewer*>(create->lpCreateParams);
			self->m_window = window;
			::SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
		}
		return self ? self->HandleMessage(message, wParam, lParam)
			: ::DefWindowProcW(window, message, wParam, lParam);
	}

	gfx::GfxVM::Rect SiteBounds() const
	{
		const double width = static_cast<double>(std::max(1, m_clientWidth - kSiteMargin * 2));
		const double height = static_cast<double>(
			std::max(1, m_clientHeight - kHeaderHeight - kStatusHeight - kSiteMargin));
		return {
			static_cast<double>(kSiteMargin),
			static_cast<double>(kHeaderHeight),
			width,
			height
		};
	}

	void Reset()
	{
		m_sandbox.reset();
		m_vm = std::make_unique<gfx::GfxVM>();
		m_sandbox = std::make_unique<gfx::dock::NatsuDockSandbox>(
			*m_vm,
			gfx::dock::MakeVisualStudioScenario(),
			gfx::dock::MakeVisualStudioScenarioPolicies(),
			SiteBounds());
	}

	void SendPointer(gfx::GfxVM::PointerEventType type, LPARAM lParam)
	{
		if (!m_vm) return;
		const gfx::GfxVM::Point point{
			static_cast<double>(GET_X_LPARAM(lParam)),
			static_cast<double>(GET_Y_LPARAM(lParam))
		};
		(void)m_vm->SendPointer(type, point);
		if (m_vm->CaptureWindow() && ::GetCapture() != m_window) {
			::SetCapture(m_window);
		}
		else if (!m_vm->CaptureWindow() && ::GetCapture() == m_window) {
			::ReleaseCapture();
		}
		::InvalidateRect(m_window, nullptr, FALSE);
	}

	void SendKey(gfx::GfxVM::KeyEventType type, WPARAM key)
	{
		if (!m_vm) return;
		gfx::GfxVM::KeyEvent event;
		event.type = type;
		event.key = static_cast<std::uint32_t>(key);
		event.shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
		event.control = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
		event.alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
		(void)m_vm->SendKey(event);
		if (!m_vm->CaptureWindow() && ::GetCapture() == m_window) ::ReleaseCapture();
		::InvalidateRect(m_window, nullptr, FALSE);
	}

	void DrawPane(HDC dc, const DockNode& pane, const DockPaneGeometry& geometry)
	{
		const bool document = pane.paneKind == DockPaneMode::DocumentWell;
		RECT outer = ToRect(geometry.bounds);
		RECT content = ToRect(geometry.contentBounds);
		Fill(dc, outer, RGB(53, 56, 62));
		Fill(dc, content, document ? RGB(30, 30, 30) : RGB(37, 37, 38));
		Frame(dc, outer, RGB(78, 82, 89));

		if (!document) {
			RECT caption = ToRect(geometry.captionBounds);
			Fill(dc, caption, RGB(44, 93, 145));
			caption.left += 8;
			Text(dc, pane.activeContent, caption, RGB(255, 255, 255),
				DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
		}

		const DockTabStripGeometry tabs = DockLayoutEngine::ComputeTabs(
			pane,
			geometry.tabStripBounds,
			{},
			[](std::wstring_view value) { return 7.0 * static_cast<double>(value.size()); });
		for (const DockTabGeometry& tab : tabs.visibleTabs) {
			RECT tabRect = ToRect(tab.bounds);
			Fill(dc, tabRect, tab.active ? RGB(63, 63, 70) : RGB(42, 42, 45));
			if (tab.active) Frame(dc, tabRect, RGB(0, 122, 204));
			tabRect.left += 8;
			tabRect.right -= 6;
			Text(dc, tab.contentId, tabRect,
				tab.active ? RGB(255, 255, 255) : RGB(205, 205, 205),
				DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
		}

		RECT bodyText = content;
		bodyText.left += 18;
		bodyText.top += 18;
		Text(dc, pane.activeContent.empty() ? L"Empty DocumentWell" : pane.activeContent,
			bodyText, RGB(170, 170, 175), DT_SINGLELINE | DT_END_ELLIPSIS);
	}

	void DrawSite(HDC dc, const DockNode* root, const DockRectDip& bounds, bool floating)
	{
		if (!root) return;
		RECT host = ToRect(bounds);
		if (floating) {
			RECT shadow = host;
			::OffsetRect(&shadow, 7, 7);
			Fill(dc, shadow, RGB(15, 15, 15));
			Fill(dc, host, RGB(45, 45, 48));
			Frame(dc, host, RGB(0, 122, 204));
		}
		const DockLayoutGeometry geometry = DockLayoutEngine::Compute(root, bounds);
		for (const auto& [paneId, paneGeometry] : geometry.panes) {
			const DockNode* pane = DockLayoutModel::FindNode(m_sandbox->Workspace().Layout(), paneId);
			if (pane) DrawPane(dc, *pane, paneGeometry);
		}
		for (const DockSplitterGeometry& splitter : geometry.splitters) {
			Fill(dc, ToRect(splitter.bounds), RGB(24, 24, 25));
		}
	}

	void Paint(HDC target)
	{
		RECT client{};
		::GetClientRect(m_window, &client);
		const int width = std::max(1L, client.right - client.left);
		const int height = std::max(1L, client.bottom - client.top);
		const HDC buffer = ::CreateCompatibleDC(target);
		const HBITMAP bitmap = ::CreateCompatibleBitmap(target, width, height);
		const HGDIOBJ oldBitmap = ::SelectObject(buffer, bitmap);
		const HFONT font = ::CreateFontW(
			-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
			OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
			DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
		const HGDIOBJ oldFont = ::SelectObject(buffer, font);

		Fill(buffer, client, RGB(24, 24, 25));
		RECT header{ 0, 0, width, kHeaderHeight };
		Fill(buffer, header, RGB(37, 37, 38));
		header.left = 14;
		Text(buffer,
			L"GfxVM / real Natsu model   Drag tabs • Ctrl disables docking • Esc cancels • F5 resets",
			header, RGB(235, 235, 235), DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);

		if (m_sandbox) {
			const DockLayoutSnapshot& layout = m_sandbox->Workspace().Layout();
			DrawSite(buffer, layout.root.get(), {
				m_sandbox->SiteBounds().x,
				m_sandbox->SiteBounds().y,
				m_sandbox->SiteBounds().width,
				m_sandbox->SiteBounds().height
			}, false);
			for (const DockFloatingWindowState& floating : layout.floatingWindows) {
				DrawSite(buffer, floating.root.get(), floating.bounds, true);
			}

			if (const auto& candidate = m_sandbox->VisibleDropCandidate()) {
				RECT preview = ToRect(candidate->previewBounds);
				Frame(buffer, preview, RGB(0, 170, 255));
				::InflateRect(&preview, -1, -1);
				Frame(buffer, preview, RGB(0, 110, 190));
				const int centerX = (preview.left + preview.right) / 2;
				const int centerY = (preview.top + preview.bottom) / 2;
				RECT guide{ centerX - 22, centerY - 22, centerX + 22, centerY + 22 };
				Fill(buffer, guide, RGB(52, 73, 94));
				Frame(buffer, guide, RGB(0, 170, 255));
			}

			RECT status{ 0, height - kStatusHeight, width, height };
			Fill(buffer, status, RGB(0, 122, 204));
			std::wstring statusText = L"Active: " + layout.activeContent +
				L"    Virtual capture: " + std::to_wstring(m_vm->CaptureWindow()) +
				L"    Floating trees: " + std::to_wstring(layout.floatingWindows.size()) +
				L"    Trace events: " + std::to_wstring(m_vm->Trace().size());
			status.left += 10;
			Text(buffer, statusText, status, RGB(255, 255, 255),
				DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
		}

		::BitBlt(target, 0, 0, width, height, buffer, 0, 0, SRCCOPY);
		::SelectObject(buffer, oldFont);
		::SelectObject(buffer, oldBitmap);
		::DeleteObject(font);
		::DeleteObject(bitmap);
		::DeleteDC(buffer);
	}

	LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message) {
		case WM_CREATE: {
			RECT client{};
			::GetClientRect(m_window, &client);
			m_clientWidth = client.right;
			m_clientHeight = client.bottom;
			try {
				Reset();
			}
			catch (const std::exception& error) {
				::MessageBoxA(m_window, error.what(), "Could not initialize sandbox", MB_ICONERROR);
				return -1;
			}
			return 0;
		}
		case WM_SIZE:
			m_clientWidth = LOWORD(lParam);
			m_clientHeight = HIWORD(lParam);
			if (m_sandbox && m_clientWidth > 100 && m_clientHeight > 100) {
				m_sandbox->SetSiteBounds(SiteBounds());
			}
			::InvalidateRect(m_window, nullptr, FALSE);
			return 0;
		case WM_LBUTTONDOWN:
			::SetFocus(m_window);
			SendPointer(gfx::GfxVM::PointerEventType::Down, lParam);
			return 0;
		case WM_MOUSEMOVE:
			SendPointer(gfx::GfxVM::PointerEventType::Move, lParam);
			return 0;
		case WM_LBUTTONUP:
			SendPointer(gfx::GfxVM::PointerEventType::Up, lParam);
			return 0;
		case WM_CAPTURECHANGED:
			if (m_vm && m_vm->CaptureWindow()) {
				m_vm->LoseCapture();
				::InvalidateRect(m_window, nullptr, FALSE);
			}
			return 0;
		case WM_CANCELMODE:
			if (m_vm) m_vm->LoseCapture();
			::InvalidateRect(m_window, nullptr, FALSE);
			return 0;
		case WM_KEYDOWN:
			if (wParam == VK_F5) {
				Reset();
				::InvalidateRect(m_window, nullptr, FALSE);
				return 0;
			}
			SendKey(gfx::GfxVM::KeyEventType::Down, wParam);
			return 0;
		case WM_KEYUP:
			SendKey(gfx::GfxVM::KeyEventType::Up, wParam);
			return 0;
		case WM_ERASEBKGND:
			return 1;
		case WM_PAINT: {
			PAINTSTRUCT paint{};
			const HDC dc = ::BeginPaint(m_window, &paint);
			Paint(dc);
			::EndPaint(m_window, &paint);
			return 0;
		}
		case WM_DESTROY:
			::PostQuitMessage(0);
			return 0;
		default:
			return ::DefWindowProcW(m_window, message, wParam, lParam);
		}
	}

	HINSTANCE m_instance = nullptr;
	HWND m_window = nullptr;
	int m_clientWidth = 1;
	int m_clientHeight = 1;
	std::unique_ptr<gfx::GfxVM> m_vm;
	std::unique_ptr<gfx::dock::NatsuDockSandbox> m_sandbox;
};

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
	SandboxViewer viewer(instance);
	return viewer.Run(showCommand);
}
