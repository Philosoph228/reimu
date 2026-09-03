#include <gfx/GfxVM.hpp>
#include <gfx/win32emu/VirtualUser32.hpp>
#include <samples/win32_demo/Win32Demo.hpp>

#include <algorithm>
#include <iostream>
#include <string_view>

namespace {

const gfx::win32emu::VirtualWindowSnapshot* FindByText(
	const std::vector<gfx::win32emu::VirtualWindowSnapshot>& windows,
	std::wstring_view text)
{
	for (const auto& window : windows) {
		if (window.text == text) return &window;
	}
	return nullptr;
}

} // namespace

int main()
{
	gfx::GfxVM vm;
	gfx::win32emu::VirtualWin32Context context(vm);
	gfx::win32emu::ScopedVirtualWin32Context activate(context);
	HWND root = CreateWin32DemoWindow(0, 0, 640, 360);
	if (!root) {
		std::cerr << "shared Win32 demo virtual test: create failed\n";
		return 1;
	}
	(void)gfx::win32emu::ShowWindow(root, SW_SHOW);

	auto windows = context.Snapshot();
	const auto rootEntry = std::find_if(windows.begin(), windows.end(),
		[root](const auto& window) { return window.handle == root && window.visible; });
	if (rootEntry == windows.end()) {
		std::cerr << "shared Win32 demo virtual test: show failed\n";
		return 1;
	}
	const auto* increment = FindByText(windows, L"Increment counter");
	if (!increment || !FindByText(windows, L"Button clicks: 0")) {
		std::cerr << "shared Win32 demo virtual test: controls missing\n";
		return 2;
	}
	const gfx::GfxVM::Point center{
		(increment->bounds.left + increment->bounds.right) / 2.0,
		(increment->bounds.top + increment->bounds.bottom) / 2.0};
	if (!vm.SendPointer(gfx::GfxVM::PointerEventType::Down, center) ||
		!vm.SendPointer(gfx::GfxVM::PointerEventType::Up, center)) {
		std::cerr << "shared Win32 demo virtual test: pointer dispatch failed\n";
		return 3;
	}
	if (!FindByText(context.Snapshot(), L"Button clicks: 1")) {
		std::cerr << "shared Win32 demo virtual test: WM_COMMAND missing\n";
		return 4;
	}

	if (!gfx::win32emu::DestroyWindow(root) || !context.Snapshot().empty()) {
		std::cerr << "shared Win32 demo virtual test: window leak\n";
		return 5;
	}
	std::cout << "shared Win32 demo virtual test: PASS\n";
	return 0;
}
