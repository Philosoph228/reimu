#include <samples/win32_demo/Win32Demo.hpp>

int APIENTRY wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int showCommand)
{
	HWND window = CreateWin32DemoWindow(CW_USEDEFAULT, CW_USEDEFAULT, 640, 360);
	if (!window) return 1;
	(void)ShowWindow(window, showCommand);
	(void)UpdateWindow(window);

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0) {
		(void)TranslateMessage(&message);
		(void)DispatchMessageW(&message);
	}
	return static_cast<int>(message.wParam);
}
