#include "precomp.hpp"

#include <gfx/GfxWin32.hpp>   // Using DrawBitmapOnDC
#include <gfx/ui/EnvBase.hpp> // Using EnvBase

#include "MyGfxApp/MyGfxApp.hpp"
#include "panitent/PanitentApp.hpp"
#include "win32/Window.h"
#include "win32glue.hpp"

#include "gfx/shell/ShellApp.hpp"
#ifdef GFX_ENABLE_NATSU_DOCK_LAB
#include "gfx/shell/apps/natsu_dock/NatsuDockApp.hpp"
#endif
#ifdef GFX_ENABLE_WIN32_DEMO
#include "gfx/shell/apps/win32_demo/Win32DemoApp.hpp"
#endif

namespace {

gfx::ui::KeyEvent MakeKeyEvent(UINT virtualKey, LPARAM lParam) {
    return {
        static_cast<uint32_t>(virtualKey),
        (::GetKeyState(VK_SHIFT) & 0x8000) != 0,
        (::GetKeyState(VK_CONTROL) & 0x8000) != 0,
        (::GetKeyState(VK_MENU) & 0x8000) != 0,
        (lParam & (1 << 30)) != 0,
    };
}

std::string Utf8FromCodepoint(uint32_t codepoint) {
    std::string result;

    if (codepoint <= 0x7F) {
        result.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        result.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        result.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0x10FFFF) {
        result.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        result.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }

    return result;
}

bool TryMakeCharEvent(WPARAM wParam, gfx::ui::CharEvent& event) {
    static wchar_t pendingHighSurrogate = 0;

    wchar_t ch = static_cast<wchar_t>(wParam);
    if (ch >= 0xD800 && ch <= 0xDBFF) {
        pendingHighSurrogate = ch;
        return false;
    }

    uint32_t codepoint = static_cast<uint32_t>(ch);
    if (ch >= 0xDC00 && ch <= 0xDFFF) {
        if (!pendingHighSurrogate) {
            return false;
        }

        codepoint = 0x10000 + (((static_cast<uint32_t>(pendingHighSurrogate) - 0xD800) << 10)
                                  | (static_cast<uint32_t>(ch) - 0xDC00));
        pendingHighSurrogate = 0;
    } else {
        pendingHighSurrogate = 0;
    }

    event.codepoint = codepoint;
    event.utf8 = Utf8FromCodepoint(codepoint);
    return !event.utf8.empty();
}

} // namespace

// Win32CanvasHost
Win32CanvasHost::Win32CanvasHost(HWND hwnd)
    : m_hwnd(hwnd) {}

void Win32CanvasHost::InvalidateRegion(const gfx::math::Rect& r) {
    ::InvalidateRect(m_hwnd, nullptr, TRUE);
}
void Win32CanvasHost::PaintNow() {
    ::InvalidateRect(m_hwnd, nullptr, TRUE);
}
void Win32CanvasHost::SetMouseCursor(gfx::ui::MouseCursor cursor) {
    LPCWSTR cursorId = IDC_ARROW;
    switch (cursor) {
    case gfx::ui::MouseCursor::SizeWE:
        cursorId = IDC_SIZEWE;
        break;
    case gfx::ui::MouseCursor::SizeNS:
        cursorId = IDC_SIZENS;
        break;
    case gfx::ui::MouseCursor::SizeNWSE:
        cursorId = IDC_SIZENWSE;
        break;
    case gfx::ui::MouseCursor::SizeNESW:
        cursorId = IDC_SIZENESW;
        break;
    default:
        cursorId = IDC_ARROW;
        break;
    }

    ::SetCursor(::LoadCursor(nullptr, cursorId));
}

// GfxHostWnd
void GfxHostWnd::PreCreate(CREATESTRUCT& cs) {
    RECT workArea{};
    if (!::SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0)) {
        workArea = {0, 0, 1280, 800};
    }

    constexpr LONG preferredWidth = 1280;
    constexpr LONG preferredHeight = 800;
    const LONG availableWidth = std::max<LONG>(320, workArea.right - workArea.left);
    const LONG availableHeight = std::max<LONG>(240, workArea.bottom - workArea.top);
    cs.cx = std::min(preferredWidth, availableWidth);
    cs.cy = std::min(preferredHeight, availableHeight);
    cs.x = workArea.left + (availableWidth - cs.cx) / 2;
    cs.y = workArea.top + (availableHeight - cs.cy) / 2;
    cs.style = WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS;
    cs.lpszName = L"gfx Virtual Desktop";
}

void GfxHostWnd::PreRegisterClass(WNDCLASSEX& wcex) {
    wcex.style |= CS_DBLCLKS;
    wcex.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    wcex.lpszClassName = L"MainWindowClass";
}

void GfxHostWnd::OnCreate(HWND hwnd, LPCREATESTRUCT lpcs) {
	m_canvasHost = std::make_shared<Win32CanvasHost>(hwnd);
	gfx::ui::EnvBase::SetCanvasHost(m_canvasHost.get());

    gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::ShellApp>());
    gfx::ui::EnvBase::RunApp(std::make_unique<MyGfxApp>());
#ifdef GFX_ENABLE_NATSU_DOCK_LAB
	gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::apps::natsu_dock::NatsuDockApp>());
#endif
#ifdef GFX_ENABLE_WIN32_DEMO
	gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::apps::win32_demo::Win32DemoApp>());
#endif
}

void GfxHostWnd::OnSize(UINT message, UINT type, SIZE size) {
    // NotifyDisplayChange();
    gfx::ui::EnvBase::EnumWindows(std::bind(&GfxHostWnd::NotifyDisplayChange, this, std::placeholders::_1, std::placeholders::_2), 0);

    Window::OnSize(message, type, size);
}

BOOL GfxHostWnd::OnDestroy() {
    ::PostQuitMessage(0);
    return TRUE;
}

void GfxHostWnd::OnMouseMove(int x, int y, UINT keyFlags) {
    gfx::ui::EnvBase::FireMouseEvent(gfx::ui::InternalMouseEventType::Move, x, y);
}

void GfxHostWnd::OnLButtonDown(int x, int y, UINT keyFlags) {
    ::SetFocus(GetHWND());
    gfx::ui::EnvBase::FireMouseEvent(gfx::ui::InternalMouseEventType::Down, x, y);
}

void GfxHostWnd::OnLButtonUp(int x, int y, UINT keyFlags) {
    gfx::ui::EnvBase::FireMouseEvent(gfx::ui::InternalMouseEventType::Up, x, y);
}

void GfxHostWnd::OnLButtonDoubleClick(int x, int y, UINT keyFlags) {
    ::SetFocus(GetHWND());
    gfx::ui::EnvBase::FireMouseEvent(gfx::ui::InternalMouseEventType::DoubleClick, x, y);
}

void GfxHostWnd::OnKeyDown(UINT virtualKey, LPARAM lParam) {
    gfx::ui::EnvBase::FireKeyDown(MakeKeyEvent(virtualKey, lParam));
}

void GfxHostWnd::OnKeyUp(UINT virtualKey, LPARAM lParam) {
    gfx::ui::EnvBase::FireKeyUp(MakeKeyEvent(virtualKey, lParam));
}

void GfxHostWnd::OnChar(WPARAM wParam, LPARAM lParam) {
    gfx::ui::CharEvent event{};
    if (TryMakeCharEvent(wParam, event)) {
        gfx::ui::EnvBase::FireChar(event);
    }
}

void GfxHostWnd::OnPaint(HDC hdc, PPAINTSTRUCT pps) {
    RECT rcClient{};
    GetClientRect(&rcClient);

    gfx::Bitmap bitmap(rcClient.right, rcClient.bottom, gfx::Bitmap::Depth::Bpp32);

    gfx::GraphicsContext gc{};
    gc.SelectBitmap(bitmap);
    gc.SetColor(0x2270a0FF);
    gc.DrawRectangle(0, 0, rcClient.right, rcClient.bottom, true);

    gc.SetColor(0x000000FF);

    // TODO: IDK for now how to pass host's GDI update region to gfx
    gfx::Region updateRegion = gfx::Region::FromRect(bitmap.GetSize().ToRect());
    gfx::ui::EnvBase::Draw(gc, updateRegion);

    gfx::DrawBitmapOnDC(hdc, bitmap);
}

LRESULT GfxHostWnd::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_MOUSEMOVE:
        OnMouseMove(static_cast<int>(static_cast<short>(LOWORD(lParam))),
            static_cast<int>(static_cast<short>(HIWORD(lParam))), static_cast<UINT>(wParam));
        return 0;
    case WM_LBUTTONDOWN:
        OnLButtonDown(static_cast<int>(static_cast<short>(LOWORD(lParam))),
            static_cast<int>(static_cast<short>(HIWORD(lParam))), static_cast<UINT>(wParam));
        return 0;
    case WM_LBUTTONUP:
        OnLButtonUp(static_cast<int>(static_cast<short>(LOWORD(lParam))),
            static_cast<int>(static_cast<short>(HIWORD(lParam))), static_cast<UINT>(wParam));
        return 0;
    case WM_LBUTTONDBLCLK:
        OnLButtonDoubleClick(static_cast<int>(static_cast<short>(LOWORD(lParam))),
            static_cast<int>(static_cast<short>(HIWORD(lParam))), static_cast<UINT>(wParam));
        return 0;
    case WM_KEYDOWN:
        OnKeyDown(static_cast<UINT>(wParam), lParam);
        return 0;
    case WM_SYSKEYDOWN:
        OnKeyDown(static_cast<UINT>(wParam), lParam);
        break;
    case WM_KEYUP:
        OnKeyUp(static_cast<UINT>(wParam), lParam);
        return 0;
    case WM_SYSKEYUP:
        OnKeyUp(static_cast<UINT>(wParam), lParam);
        break;
    case WM_CHAR:
        OnChar(wParam, lParam);
        return 0;
    }

    return DefaultWndProc(hWnd, message, wParam, lParam);
}

bool GfxHostWnd::NotifyDisplayChange(gfx::ui::WidgetImpl* pWidgetImpl, void* lParam) {
    if (pWidgetImpl) {
        RECT rcClient{};
        GetClientRect(&rcClient);

        int displayWidth = rcClient.right;
        int displayHeight = rcClient.bottom;

        void* displayDimLParam = gfx::ui::GfxMakeLParam(displayWidth, displayHeight);

        gfx::ui::EnvBase::SendMessage(pWidgetImpl, gfx::ui::WidgetMessage::DisplayChange, reinterpret_cast<void*>(32),
            displayDimLParam);

        return true;
    }

    return false;
}
