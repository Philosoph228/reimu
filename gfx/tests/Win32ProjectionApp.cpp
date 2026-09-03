#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <array>
#include <cstdint>
#include <cwchar>

namespace {

constexpr UINT kProbeMessage = WM_APP + 17;
int g_createCount = 0;
int g_destroyCount = 0;
int g_probeResult = 0;

LRESULT CALLBACK ProjectionWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_CREATE:
		++g_createCount;
		return 0;
	case WM_DESTROY:
		++g_destroyCount;
		return 0;
	case kProbeMessage:
		g_probeResult = static_cast<int>(wParam) + static_cast<int>(lParam);
		return g_probeResult;
	default:
		return DefWindowProcW(window, message, wParam, lParam);
	}
}

int Fail(int code)
{
	return code;
}

} // namespace

// This file intentionally contains ordinary Win32 calls only. CMake compiles
// it once against user32.dll and once through Win32Redirect.hpp.
extern "C" int RunWin32ProjectionProgram()
{
	g_createCount = 0;
	g_destroyCount = 0;
	g_probeResult = 0;

	WNDCLASSEXW windowClass{ sizeof(windowClass) };
	windowClass.lpfnWndProc = ProjectionWindowProc;
	windowClass.hInstance = ::GetModuleHandleW(nullptr);
	windowClass.lpszClassName = L"GfxWin32ProjectionProbe";
	const ATOM atom = RegisterClassExW(&windowClass);
	if (!atom) return Fail(10);

	HWND parent = CreateWindowExW(
		0, windowClass.lpszClassName, L"Projection parent",
		WS_OVERLAPPED, 10, 20, 320, 200,
		nullptr, nullptr, windowClass.hInstance, nullptr);
	if (!parent || !IsWindow(parent)) return Fail(11);
	HWND child = CreateWindowExW(
		0, windowClass.lpszClassName, L"Projection child",
		WS_CHILD, 7, 9, 100, 60,
		parent, reinterpret_cast<HMENU>(101), windowClass.hInstance, nullptr);
	if (!child || !IsWindow(child) || GetParent(child) != parent) return Fail(12);
	if (g_createCount != 2) return Fail(13);

	SetWindowLongPtrW(child, GWLP_USERDATA, static_cast<LONG_PTR>(0x12345678));
	if (GetWindowLongPtrW(child, GWLP_USERDATA) != static_cast<LONG_PTR>(0x12345678)) return Fail(14);
	if (!SetWindowTextW(child, L"Updated virtual child")) return Fail(15);
	std::array<wchar_t, 64> title{};
	if (GetWindowTextW(child, title.data(), static_cast<int>(title.size())) <= 0 ||
		std::wcscmp(title.data(), L"Updated virtual child") != 0 ||
		GetWindowTextLengthW(child) != 21) return Fail(16);

	RECT parentBefore{};
	RECT childBefore{};
	RECT childClient{};
	if (!GetWindowRect(parent, &parentBefore) || !GetWindowRect(child, &childBefore) ||
		!GetClientRect(child, &childClient) || childClient.left != 0 || childClient.top != 0 ||
		childClient.right != 100 || childClient.bottom != 60) return Fail(17);
	POINT origin{};
	if (!ClientToScreen(child, &origin) || origin.x != childBefore.left || origin.y != childBefore.top ||
		!ScreenToClient(child, &origin) || origin.x != 0 || origin.y != 0) return Fail(18);

	if (!MoveWindow(parent, 30, 45, 400, 240, FALSE)) return Fail(19);
	RECT parentAfter{};
	RECT childAfter{};
	if (!GetWindowRect(parent, &parentAfter) || !GetWindowRect(child, &childAfter)) return Fail(20);
	if ((parentAfter.left - parentBefore.left) != (childAfter.left - childBefore.left) ||
		(parentAfter.top - parentBefore.top) != (childAfter.top - childBefore.top)) return Fail(21);

	HWND alternateParent = CreateWindowExW(
		0, windowClass.lpszClassName, L"Alternate projection parent",
		WS_OVERLAPPED, 500, 20, 240, 160,
		nullptr, nullptr, windowClass.hInstance, nullptr);
	if (!alternateParent || g_createCount != 3) return Fail(30);
	if (SetParent(child, alternateParent) != parent || GetParent(child) != alternateParent) return Fail(31);
	if (SetParent(child, parent) != alternateParent || GetParent(child) != parent) return Fail(32);

	(void)ShowWindow(parent, SW_SHOW);
	(void)ShowWindow(child, SW_SHOW);
	(void)SetFocus(child);
	if (GetFocus() != child) return Fail(22);
	(void)SetCapture(child);
	if (GetCapture() != child || !ReleaseCapture() || GetCapture() != nullptr) return Fail(23);
	if (!SetForegroundWindow(parent) || GetForegroundWindow() != parent) return Fail(24);

	if (!PostMessageW(parent, kProbeMessage, 20, 22)) return Fail(25);
	MSG message{};
	if (!PeekMessageW(&message, parent, kProbeMessage, kProbeMessage, PM_REMOVE)) return Fail(26);
	if (DispatchMessageW(&message) != 42 || g_probeResult != 42) return Fail(27);

	if (!DestroyWindow(alternateParent)) return Fail(33);
	if (!DestroyWindow(parent) || IsWindow(parent) || IsWindow(child) || g_destroyCount != 3) return Fail(28);
	if (!UnregisterClassW(windowClass.lpszClassName, windowClass.hInstance)) return Fail(29);
	return 0;
}
