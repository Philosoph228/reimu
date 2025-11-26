#include "Base.h"

#include "DynamicLayout.h"

#include "Window.h"

#include "WindowMap.h"
#include <stdexcept>
#include <string>

#include "Dialog.h"

#include "Util.h"

#include <crtdbg.h>

#define ASSERT(expr) _ASSERTE(expr)

Window::Window() :
    m_hInstance(::GetModuleHandle(nullptr)), m_hFont(nullptr), m_hMenu(nullptr), m_hParent(nullptr), m_hwnd(nullptr),
    m_pfnPrevWindowProc(nullptr), m_pDynamicLayout(nullptr), m_fCustomControl(FALSE) {
    m_currentWindow = nullptr;

    ::ZeroMemory(&m_createStruct, sizeof(CREATESTRUCT));
    ::ZeroMemory(&m_windowClass, sizeof(WNDCLASSEX));

    // Create default window class
    WNDCLASSEX wcex{};
    if (!::GetClassInfoEx(m_hInstance, g_defaultClassName.c_str(), &wcex)) {
        wcex.cbSize = sizeof(wcex);
        wcex.style = CS_DBLCLKS;
        wcex.lpfnWndProc = StaticWndProc;
        wcex.hInstance = m_hInstance;
        wcex.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
        wcex.hbrBackground = reinterpret_cast<HBRUSH>(::GetStockObject(WHITE_BRUSH));
        wcex.lpszClassName = g_defaultClassName.c_str();
        ::RegisterClassEx(&wcex);
    }
}

Window::Window(HWND hwnd) :
    m_hInstance(::GetModuleHandle(nullptr)), m_hFont(nullptr), m_hMenu(nullptr), m_hParent(nullptr), m_hwnd(nullptr),
    m_pfnPrevWindowProc(nullptr), m_pDynamicLayout(nullptr), m_fCustomControl(FALSE) {
    m_currentWindow = nullptr;
    m_hwnd = hwnd;
}

Window::~Window() {
    if (m_pDynamicLayout) {
        delete m_pDynamicLayout;
        m_pDynamicLayout = nullptr;
    }
}

void Window::Attach(HWND hwnd) {
    ASSERT(hwnd && ::IsWindow(hwnd));
    if (!m_fCustomControl)
        Detach();

    if (::IsWindow(hwnd)) {
        if (!WindowMap::Instance().GetWindow(hwnd)) {
            WindowMap::Instance().Add(hwnd, this);
            if (!m_fCustomControl)
                Subclass(hwnd);
            else
                m_hwnd = hwnd;
        }
    }
}

HWND Window::Create(HWND hwndParent) {
    PreRegisterClass(m_windowClass);
    if (m_windowClass.lpszClassName) {
        RegisterClass(m_windowClass);
        m_createStruct.lpszClass = m_windowClass.lpszClassName;
    }

    PreCreate(m_createStruct);
    if (!m_createStruct.lpszClass) {
        m_createStruct.lpszClass = g_defaultClassName.c_str();
    }
    if (!m_hParent && m_createStruct.hwndParent) {
        hwndParent = m_createStruct.hwndParent;
    }

    DWORD dwStyle;
    if (m_createStruct.style) {
        dwStyle = m_createStruct.style;
    } else {
        dwStyle |= WS_VISIBLE | (hwndParent ? WS_CHILD : WS_OVERLAPPEDWINDOW);
    }

    bool cxOrCy = m_createStruct.cx || m_createStruct.cy;
    int x = cxOrCy ? m_createStruct.x : CW_USEDEFAULT;
    int y = cxOrCy ? m_createStruct.y : CW_USEDEFAULT;
    int cx = cxOrCy ? m_createStruct.cx : CW_USEDEFAULT;
    int cy = cxOrCy ? m_createStruct.cy : CW_USEDEFAULT;

    return Create(m_createStruct.dwExStyle, m_createStruct.lpszClass, m_createStruct.lpszName, dwStyle, x, y, cx, cy,
        hwndParent, m_createStruct.hMenu, m_createStruct.lpCreateParams);
}

HWND Window::Create(DWORD dwExStyle, PCWSTR pcszClassName, PCWSTR pcszTitle, DWORD dwStyle, int x, int y, int cx,
    int cy, HWND hwndParent, HMENU hMenu, LPVOID param) {
    Destroy();

    m_currentWindow = this;

    m_hMenu = hMenu;
    m_hParent = hwndParent;

    m_hwnd = ::CreateWindowEx(dwExStyle, pcszClassName, pcszTitle, dwStyle, x, y, cx, cy, hwndParent, hMenu,
        m_hInstance, param);

    WNDCLASSEX wcex{};
    ::GetClassInfoEx(m_hInstance, pcszClassName, &wcex);
    if (wcex.lpfnWndProc != reinterpret_cast<WNDPROC>(StaticWndProc)) {
        Subclass(m_hwnd);
        OnCreate(m_hwnd, &m_createStruct);
    }

    m_currentWindow = nullptr;

    return m_hwnd;
}

HWND Window::Detach() {
    HWND hwnd = m_hwnd;
    if (m_pfnPrevWindowProc) {
        UnSubclass();
    }
    WindowMap::Instance().Remove(this);
    m_hwnd = nullptr;
    return hwnd;
}

void Window::Destroy() {
    ::DestroyWindow(m_hwnd);
    m_hwnd = nullptr;
}

void Window::PreCreate(CREATESTRUCT& cs) {
    m_createStruct.cx = cs.x;
    m_createStruct.cy = cs.y;
    m_createStruct.dwExStyle = cs.dwExStyle;
    m_createStruct.hInstance = m_hInstance;
    m_createStruct.hMenu = cs.hMenu;
    m_createStruct.hwndParent = cs.hwndParent;
    m_createStruct.lpCreateParams = cs.lpCreateParams;
    m_createStruct.lpszClass = cs.lpszClass;
    m_createStruct.lpszName = cs.lpszName;
    m_createStruct.style = cs.style;
    m_createStruct.x = cs.x;
    m_createStruct.y = cs.y;
}

void Window::PreRegisterClass(WNDCLASSEX& wcex) {
    m_windowClass.style = wcex.style;
    m_windowClass.lpfnWndProc = StaticWndProc;
    m_windowClass.cbClsExtra = wcex.cbClsExtra;
    m_windowClass.cbWndExtra = wcex.cbWndExtra;
    m_windowClass.hInstance = m_hInstance;
    m_windowClass.hIcon = wcex.hIcon;
    m_windowClass.hCursor = wcex.hCursor;
    m_windowClass.hbrBackground = wcex.hbrBackground;
    m_windowClass.lpszMenuName = wcex.lpszMenuName;
    m_windowClass.lpszClassName = wcex.lpszClassName;
}

BOOL Window::IsWindow() const {
    return ::IsWindow(m_hwnd);
}

LRESULT Window::SendMessage(UINT message, WPARAM wParam, LPARAM lParam) const {
    return ::SendMessage(m_hwnd, message, wParam, lParam);
}

BOOL Window::Show(int cmd_show) const {
    return ::ShowWindow(m_hwnd, cmd_show);
}

HWND Window::GetHWND() const {
    return m_hwnd;
}

void Window::SetHWND(HWND hwnd) {
    m_hwnd = hwnd;
}

BOOL Window::SetPosition(HWND hwndInsertAfter, int x, int y, int w, int h, UINT flags) const {
    return ::SetWindowPos(m_hwnd, hwndInsertAfter, x, y, w, h, flags);
}

DWORD Window::GetStyle() const {
    return static_cast<DWORD>(::GetWindowLongPtr(m_hwnd, GWL_STYLE));
}

DWORD Window::SetStyle(DWORD dwStyle) const {
    return static_cast<DWORD>(::SetWindowLongPtr(m_hwnd, GWL_STYLE, static_cast<LONG_PTR>(dwStyle)));
}

BOOL Window::ModifyStyle(DWORD dwRemove, DWORD dwAdd, UINT nFlags) const {
    DWORD dwStyle = GetStyle();
    DWORD dwNewStyle = (dwStyle & ~dwRemove) | dwAdd;
    if (dwStyle == dwNewStyle) {
        return FALSE;
    }
    SetStyle(dwStyle);

    if (nFlags) {
        SetPosition(nullptr, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | nFlags);
    }
    return TRUE;
}

DWORD Window::GetExStyle() const {
    return static_cast<DWORD>(::GetWindowLongPtr(m_hwnd, GWL_EXSTYLE));
}

std::wstring Window::GetText() const {
    int len = ::GetWindowTextLength(m_hwnd);
    std::wstring buffer(len, L'\0');
    ::GetWindowText(m_hwnd, &buffer[0], len + 1);
    return buffer;
}

LRESULT Window::SetText(PCWSTR text) const {
    return SendMessage(WM_SETTEXT, 0, reinterpret_cast<LPARAM>(text));
}

LRESULT Window::SetText(const std::wstring& text) const {
    return SetText(text.c_str());
}

int Window::GetTextLength() const {
    return ::GetWindowTextLength(m_hwnd);
}

DynamicLayout* Window::GetDynamicLayout() {
    return m_pDynamicLayout;
}

void Window::EnableDynamicLayout(bool enable) {
    if (m_pDynamicLayout) {
        delete m_pDynamicLayout;
        m_pDynamicLayout = nullptr;
    }

    if (!enable) {
        return;
    }

    m_pDynamicLayout = new DynamicLayout;
}

void Window::ResizeDynamicLayout() {
    if (m_pDynamicLayout && !::IsIconic(m_hwnd)) {
        if (!m_pDynamicLayout) {
            throw std::runtime_error("Invalid dynamic layout!");
        }
        m_pDynamicLayout->Adjust();
    }
}

BOOL Window::LoadDynamicLayoutResource(PCWSTR pszResourceName) {
    if (!IsWindow()) {
        return FALSE;
    }

    HINSTANCE hInstance = ::GetModuleHandle(nullptr);
    HRSRC hResource = ::FindResource(hInstance, pszResourceName, L"AFX_DIALOG_LAYOUT");
    if (!hResource) {
        ::MessageBox(nullptr, L"Dialog resource not found!", L"Error", MB_OK | MB_ICONERROR);
        return FALSE;
    }

    // Load resource data
    DWORD dwSize = 0;
    dwSize = SizeofResource(hInstance, hResource);
    HGLOBAL hGlobal = ::LoadResource(hInstance, hResource);
    if (!hGlobal) {
        ::MessageBox(nullptr, L"Failed to load dialog resource!", L"Error", MB_OK | MB_ICONERROR);
        ::FreeResource(hResource);
        return FALSE;
    }

    LPVOID pDialogTemplate = ::LockResource(hGlobal);
    if (!pDialogTemplate) {
        ::MessageBox(nullptr, L"Failed to lock dialog resource!", L"Error", MB_OK | MB_ICONERROR);
        UnlockResource(hResource);
        ::FreeResource(hResource);
        return FALSE;
    }

    // Load dialog template
    BOOL bResult = DynamicLayout::LoadResource(this, pDialogTemplate, dwSize);

    // Cleanup
    if (pDialogTemplate && hResource) {
        UnlockResource(hResource);
        ::FreeResource(hResource);
    }

    if (bResult) {
        InitDynamicLayout();
    }

    return bResult;
}

BOOL Window::InitDynamicLayout() {
    if (m_pDynamicLayout) {
        Dialog* dialog = dynamic_cast<Dialog*>(this);

        const bool is_child = (GetStyle() & WS_CHILD) == WS_CHILD;

        if (!is_child && dialog) {
            RECT rc;
            ::GetClientRect(m_hwnd, &rc);

            ModifyStyle(DS_MODALFRAME, WS_POPUP | WS_THICKFRAME);
            ::AdjustWindowRectEx(&rc, GetStyle(), ::IsMenu(GetMenu(m_hwnd)), GetExStyle());

            SetPosition(nullptr, 0, 0, RECTWIDTH(&rc), RECTHEIGHT(&rc),
                SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
        }
    } else {
        throw std::logic_error("Invalid dynamic layout!");
    }
}

bool Window::IsDynamicLayoutEnabled() const {
    return !!m_pDynamicLayout;
}

LRESULT Window::DefaultWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_COMMAND:
        if (OnCommand(wParam, lParam)) {
            return 0;
        }
        break;

    case WM_CREATE:
        OnCreate(hwnd, reinterpret_cast<LPCREATESTRUCT>(lParam));
        break;

    case WM_DESTROY:
        if (OnDestroy()) {
            return 0;
        }
        break;

    case WM_PAINT: {
        if (!m_pfnPrevWindowProc) {
            if (::GetUpdateRect(m_hwnd, nullptr, FALSE)) {
                PAINTSTRUCT ps;
                HDC hdc = ::BeginPaint(hwnd, &ps);
                OnPaint(hdc, &ps);
                ::EndPaint(hwnd, &ps);
            } else {
                HDC hdc = ::GetDC(hwnd);
                OnPaint(hdc, nullptr);
                ::ReleaseDC(hwnd, hdc);
            }
        }
    } break;

    case WM_SIZE: {
        SIZE size = {LOWORD(lParam, HIWORD(lParam))};
        OnSize(message, static_cast<UINT>(wParam), size);
        break;
    }
    }

    if (m_pfnPrevWindowProc) {
        return ::CallWindowProc(m_pfnPrevWindowProc, hwnd, message, wParam, lParam);
    } else {
        return ::DefWindowProc(hwnd, message, wParam, lParam);
    }
}

LRESULT Window::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    return DefaultWndProc(hwnd, message, wParam, lParam);
}

LRESULT Window::StaticWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    Window* window = WindowMap::Instance().GetWindow(hwnd);

    if (!window) {
        window = m_currentWindow;
        if (window) {
            window->SetHWND(hwnd);
            WindowMap::Instance().Add(hwnd, window);
        }
    }

    if (window) {
        return window->WndProc(hwnd, message, wParam, lParam);
    } else {
        return ::DefWindowProc(hwnd, message, wParam, lParam);
    }
}

BOOL Window::OnCommand(WPARAM wParam, LPARAM lParam) {
    return FALSE;
}

void Window::OnCreate(HWND hwnd, LPCREATESTRUCT lpcs) {
    LOGFONT lf;
    ::GetObject(::GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf);
    m_hFont = ::CreateFontIndirect(&lf);
    ::SendMessage(m_hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFont), FALSE);
}

BOOL Window::OnDestroy() {
    return FALSE;
}

void Window::OnSize(UINT message, UINT type, SIZE size) {
    ResizeDynamicLayout();
}

void Window::OnPaint(HDC hdc, PPAINTSTRUCT pps) {
}

BOOL Window::RegisterClass(WNDCLASSEX& wcex) const {
    WNDCLASSEX wcexExisting{};
    if (::GetClassInfoEx(m_hInstance, wcex.lpszClassName, &wcexExisting)) {
        wcex = wcexExisting;
        return TRUE;
    }

    wcex.cbSize = sizeof(wcex);
    wcex.hInstance = m_hInstance;
    wcex.lpfnWndProc = StaticWndProc;

    return ::RegisterClassEx(&wcex);
}

void Window::Subclass(HWND hwnd) {
    WNDPROC pfnCurrentProc = reinterpret_cast<WNDPROC>(::GetWindowLongPtr(hwnd, GWLP_WNDPROC));
    if (pfnCurrentProc != reinterpret_cast<WNDPROC>(StaticWndProc)) {
        m_pfnPrevWindowProc = reinterpret_cast<WNDPROC>(
            ::SetWindowLongPtr(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(StaticWndProc)));
        m_hwnd = hwnd;
    }
}

void Window::UnSubclass() {
    WNDPROC pfnCurrentProc = reinterpret_cast<WNDPROC>(::GetWindowLongPtr(m_hwnd, GWLP_WNDPROC));
    if (pfnCurrentProc == reinterpret_cast<WNDPROC>(StaticWndProc)) {
        ::SetWindowLongPtr(m_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(m_pfnPrevWindowProc));
        m_pfnPrevWindowProc = nullptr;
    }
}

Window* Window::m_currentWindow;
