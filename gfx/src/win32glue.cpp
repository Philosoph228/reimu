#include "precomp.hpp"

#include <gfx/GfxWin32.hpp>   // Using DrawBitmapOnDC
#include <gfx/ui/EnvBase.hpp> // Using EnvBase

#include "MyGfxApp/MyGfxApp.hpp"
#include "panitent/PanitentApp.hpp"
#include "win32/Window.h"
#include "win32glue.hpp"

#include "gfx/shell/ShellApp.hpp"

// Win32CanvasHost
Win32CanvasHost::Win32CanvasHost(HWND hwnd)
    : m_hwnd(hwnd) {}

void Win32CanvasHost::InvalidateRegion(const gfx::math::Rect& r) {
    ::InvalidateRect(m_hwnd, nullptr, TRUE);
}
void Win32CanvasHost::PaintNow() {
    ::InvalidateRect(m_hwnd, nullptr, TRUE);
}

// GfxHostWnd
void GfxHostWnd::PreCreate(CREATESTRUCT& cs) {}

void GfxHostWnd::PreRegisterClass(WNDCLASSEX& wcex) {
    wcex.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    wcex.lpszClassName = L"MainWindowClass";
}

void GfxHostWnd::OnCreate(HWND hwnd, LPCREATESTRUCT lpcs) {

    gfx::ui::EnvBase::RunApp(std::make_unique<gfx::shell::ShellApp>());
    gfx::ui::EnvBase::RunApp(std::make_unique<MyGfxApp>());

    m_canvasHost = std::make_shared<Win32CanvasHost>(hwnd);
    gfx::ui::EnvBase::SetCanvasHost(m_canvasHost.get());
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
    gfx::ui::EnvBase::FireMouseEvent(gfx::ui::InternalMouseEventType::Down, x, y);
}

void GfxHostWnd::OnLButtonUp(int x, int y, UINT keyFlags) {
    gfx::ui::EnvBase::FireMouseEvent(gfx::ui::InternalMouseEventType::Up, x, y);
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
