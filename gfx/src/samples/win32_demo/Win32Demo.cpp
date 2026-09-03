#include <samples/win32_demo/Win32Demo.hpp>

#include <new>
#include <string>

namespace {

constexpr wchar_t kDemoClassName[] = L"GfxSharedWin32DemoWindow";
constexpr int kIncrementCommand = 1001;
constexpr int kResetCommand = 1002;

struct DemoState final {
	HWND introduction = nullptr;
	HWND counter = nullptr;
	HWND increment = nullptr;
	HWND reset = nullptr;
	int clicks = 0;
};

DemoState* State(HWND window)
{
	return reinterpret_cast<DemoState*>(GetWindowLongPtrW(window, GWLP_USERDATA));
}

void UpdateCounter(DemoState& state)
{
	const std::wstring text = L"Button clicks: " + std::to_wstring(state.clicks);
	(void)SetWindowTextW(state.counter, text.c_str());
}

void Layout(HWND window, DemoState& state)
{
	RECT client{};
	if (!GetClientRect(window, &client)) return;
	const int width = client.right - client.left;
	(void)MoveWindow(state.introduction, 24, 28, (width > 48 ? width - 48 : 1), 40, TRUE);
	(void)MoveWindow(state.counter, 24, 86, 250, 28, TRUE);
	(void)MoveWindow(state.increment, 24, 132, 176, 34, TRUE);
	(void)MoveWindow(state.reset, 212, 132, 104, 34, TRUE);
}

LRESULT CALLBACK DemoWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_NCCREATE: {
		auto* state = new (std::nothrow) DemoState();
		if (!state) return FALSE;
		(void)SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(state));
		return DefWindowProcW(window, message, wParam, lParam);
	}
	case WM_CREATE: {
		DemoState* state = State(window);
		if (!state) return -1;
		state->introduction = CreateWindowExW(
			0, L"STATIC", L"One Win32 source is running on either USER32 or the gfx virtual desktop.",
			WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0,
			window, reinterpret_cast<HMENU>(1101), nullptr, nullptr);
		state->counter = CreateWindowExW(
			0, L"STATIC", L"Button clicks: 0",
			WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0,
			window, reinterpret_cast<HMENU>(1102), nullptr, nullptr);
		state->increment = CreateWindowExW(
			0, L"BUTTON", L"Increment counter",
			WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0,
			window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIncrementCommand)), nullptr, nullptr);
		state->reset = CreateWindowExW(
			0, L"BUTTON", L"Reset",
			WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 0, 0,
			window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kResetCommand)), nullptr, nullptr);
		if (!state->introduction || !state->counter || !state->increment || !state->reset) return -1;
		Layout(window, *state);
		return 0;
	}
	case WM_SIZE:
		if (DemoState* state = State(window)) Layout(window, *state);
		return 0;
	case WM_COMMAND:
		if (DemoState* state = State(window)) {
			switch (LOWORD(wParam)) {
			case kIncrementCommand:
				++state->clicks;
				UpdateCounter(*state);
				return 0;
			case kResetCommand:
				state->clicks = 0;
				UpdateCounter(*state);
				return 0;
			default:
				break;
			}
		}
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	case WM_NCDESTROY: {
		DemoState* state = State(window);
		(void)SetWindowLongPtrW(window, GWLP_USERDATA, 0);
		delete state;
		break;
	}
	default:
		break;
	}
	return DefWindowProcW(window, message, wParam, lParam);
}

bool EnsureDemoClass(HINSTANCE instance)
{
	WNDCLASSEXW windowClass{sizeof(windowClass)};
	windowClass.style = CS_HREDRAW | CS_VREDRAW;
	windowClass.lpfnWndProc = DemoWindowProc;
	windowClass.hInstance = instance;
	windowClass.hCursor = nullptr;
	windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
	windowClass.lpszClassName = kDemoClassName;
	if (RegisterClassExW(&windowClass)) return true;
	return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

} // namespace

extern "C" HWND CreateWin32DemoWindow(int x, int y, int width, int height)
{
	HINSTANCE instance = GetModuleHandleW(nullptr);
	if (!EnsureDemoClass(instance)) return nullptr;
	return CreateWindowExW(
		0,
		kDemoClassName,
		L"Shared Win32 API Demo",
		WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		x, y, width, height,
		nullptr, nullptr, instance, nullptr);
}
