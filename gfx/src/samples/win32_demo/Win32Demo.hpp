#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// Implemented once in Win32Demo.cpp. That source is compiled either normally
// against USER32 or with Win32Redirect.hpp force-included for gfx.
extern "C" HWND CreateWin32DemoWindow(int x, int y, int width, int height);
