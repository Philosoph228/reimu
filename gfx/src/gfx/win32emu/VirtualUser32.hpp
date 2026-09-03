#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <memory>
#include <string>
#include <vector>

namespace gfx {
class GfxVM;
}

namespace gfx::win32emu {

class VirtualUser32Access;

struct VirtualWindowSnapshot final {
	HWND handle = nullptr;
	HWND parent = nullptr;
	RECT bounds{};
	std::wstring className;
	std::wstring text;
	DWORD style = 0;
	DWORD extendedStyle = 0;
	bool visible = false;
	bool focused = false;
	bool captured = false;
};

// Per-desktop User32 state. There is deliberately no process singleton: a test
// may create multiple isolated Windows sessions in one process.
class VirtualWin32Context final {
public:
	explicit VirtualWin32Context(gfx::GfxVM& virtualMachine);
	~VirtualWin32Context();

	VirtualWin32Context(const VirtualWin32Context&) = delete;
	VirtualWin32Context& operator=(const VirtualWin32Context&) = delete;

	[[nodiscard]] gfx::GfxVM& VirtualMachine() noexcept;
	[[nodiscard]] std::vector<VirtualWindowSnapshot> Snapshot() const;

private:
	struct Impl;
	std::unique_ptr<Impl> m_impl;
	friend class VirtualUser32Access;
};

// Selects which virtual desktop receives ordinary WinAPI calls on this thread.
// Nested scopes restore the previous context deterministically.
class ScopedVirtualWin32Context final {
public:
	explicit ScopedVirtualWin32Context(VirtualWin32Context& context) noexcept;
	~ScopedVirtualWin32Context();

	ScopedVirtualWin32Context(const ScopedVirtualWin32Context&) = delete;
	ScopedVirtualWin32Context& operator=(const ScopedVirtualWin32Context&) = delete;

private:
	VirtualWin32Context* m_previous = nullptr;
};

[[nodiscard]] VirtualWin32Context* CurrentVirtualWin32Context() noexcept;

ATOM WINAPI RegisterClassExW(const WNDCLASSEXW* windowClass);
BOOL WINAPI UnregisterClassW(LPCWSTR className, HINSTANCE instance);
HWND WINAPI CreateWindowExW(
	DWORD extendedStyle,
	LPCWSTR className,
	LPCWSTR windowName,
	DWORD style,
	int x,
	int y,
	int width,
	int height,
	HWND parent,
	HMENU menu,
	HINSTANCE instance,
	LPVOID parameter);
BOOL WINAPI DestroyWindow(HWND window);
BOOL WINAPI IsWindow(HWND window);
BOOL WINAPI ShowWindow(HWND window, int command);
BOOL WINAPI MoveWindow(HWND window, int x, int y, int width, int height, BOOL repaint);
BOOL WINAPI SetWindowPos(
	HWND window,
	HWND insertAfter,
	int x,
	int y,
	int width,
	int height,
	UINT flags);
BOOL WINAPI GetWindowRect(HWND window, LPRECT rect);
BOOL WINAPI GetClientRect(HWND window, LPRECT rect);
BOOL WINAPI ClientToScreen(HWND window, LPPOINT point);
BOOL WINAPI ScreenToClient(HWND window, LPPOINT point);
HWND WINAPI GetParent(HWND window);
HWND WINAPI SetParent(HWND window, HWND parent);

BOOL WINAPI SetWindowTextW(HWND window, LPCWSTR text);
int WINAPI GetWindowTextW(HWND window, LPWSTR text, int maximumCount);
int WINAPI GetWindowTextLengthW(HWND window);
LONG_PTR WINAPI GetWindowLongPtrW(HWND window, int index);
LONG_PTR WINAPI SetWindowLongPtrW(HWND window, int index, LONG_PTR value);

HWND WINAPI SetFocus(HWND window);
HWND WINAPI GetFocus();
HWND WINAPI SetCapture(HWND window);
HWND WINAPI GetCapture();
BOOL WINAPI ReleaseCapture();
BOOL WINAPI BringWindowToTop(HWND window);
BOOL WINAPI SetForegroundWindow(HWND window);
HWND WINAPI GetForegroundWindow();

LRESULT WINAPI SendMessageW(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
BOOL WINAPI PostMessageW(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
BOOL WINAPI PeekMessageW(LPMSG message, HWND window, UINT minimum, UINT maximum, UINT removeMessage);
BOOL WINAPI GetMessageW(LPMSG message, HWND window, UINT minimum, UINT maximum);
BOOL WINAPI TranslateMessage(const MSG* message);
LRESULT WINAPI DispatchMessageW(const MSG* message);
LRESULT WINAPI DefWindowProcW(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
void WINAPI PostQuitMessage(int exitCode);

BOOL WINAPI InvalidateRect(HWND window, const RECT* rect, BOOL erase);
BOOL WINAPI UpdateWindow(HWND window);

} // namespace gfx::win32emu
