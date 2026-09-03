#include <gfx/GfxVM.hpp>
#include <gfx/win32emu/VirtualUser32.hpp>

#include <iostream>

extern "C" int RunWin32ProjectionProgram();

int main()
{
	gfx::GfxVM virtualMachine;
	gfx::win32emu::VirtualWin32Context context(virtualMachine);
	gfx::win32emu::ScopedVirtualWin32Context activate(context);
	if (gfx::win32emu::CurrentVirtualWin32Context() != &context) {
		std::cerr << "virtual Win32 projection: FAIL (outer context)\n";
		return 91;
	}
	const int result = RunWin32ProjectionProgram();
	if (result != 0) {
		std::cerr << "virtual Win32 projection: FAIL (step " << result << ")\n";
		return result;
	}
	if (!virtualMachine.Snapshot().empty()) {
		std::cerr << "virtual Win32 projection: FAIL (window leak)\n";
		return 90;
	}

	// A nested virtual desktop must have an independent class/window registry,
	// and leaving its scope must restore the outer desktop deterministically.
	gfx::GfxVM nestedVirtualMachine;
	gfx::win32emu::VirtualWin32Context nestedContext(nestedVirtualMachine);
	{
		gfx::win32emu::ScopedVirtualWin32Context activateNested(nestedContext);
		if (gfx::win32emu::CurrentVirtualWin32Context() != &nestedContext ||
			RunWin32ProjectionProgram() != 0 || !nestedVirtualMachine.Snapshot().empty()) {
			std::cerr << "virtual Win32 projection: FAIL (nested isolation)\n";
			return 92;
		}
	}
	if (gfx::win32emu::CurrentVirtualWin32Context() != &context) {
		std::cerr << "virtual Win32 projection: FAIL (context restore)\n";
		return 93;
	}
	std::cout << "virtual Win32 projection: PASS\n";
	return 0;
}
