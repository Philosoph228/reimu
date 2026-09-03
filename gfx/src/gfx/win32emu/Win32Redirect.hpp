#pragma once

// Include the SDK first so application code retains the real Win32 ABI types,
// structures, constants and calling conventions. Only function references are
// projected to the virtual implementation for the selected target.
#include <gfx/win32emu/VirtualUser32.hpp>

#if defined(GFX_TARGET_VIRTUAL_WIN32) && !defined(GFX_WIN32EMU_IMPLEMENTATION)

#define RegisterClassExW gfx::win32emu::RegisterClassExW
#define UnregisterClassW gfx::win32emu::UnregisterClassW
#define CreateWindowExW gfx::win32emu::CreateWindowExW
#define DestroyWindow gfx::win32emu::DestroyWindow
#define IsWindow gfx::win32emu::IsWindow
#define ShowWindow gfx::win32emu::ShowWindow
#define MoveWindow gfx::win32emu::MoveWindow
#define SetWindowPos gfx::win32emu::SetWindowPos
#define GetWindowRect gfx::win32emu::GetWindowRect
#define GetClientRect gfx::win32emu::GetClientRect
#define ClientToScreen gfx::win32emu::ClientToScreen
#define ScreenToClient gfx::win32emu::ScreenToClient
#define GetParent gfx::win32emu::GetParent
#define SetParent gfx::win32emu::SetParent

#define SetWindowTextW gfx::win32emu::SetWindowTextW
#define GetWindowTextW gfx::win32emu::GetWindowTextW
#define GetWindowTextLengthW gfx::win32emu::GetWindowTextLengthW
#define GetWindowLongPtrW gfx::win32emu::GetWindowLongPtrW
#define SetWindowLongPtrW gfx::win32emu::SetWindowLongPtrW

#define SetFocus gfx::win32emu::SetFocus
#define GetFocus gfx::win32emu::GetFocus
#define SetCapture gfx::win32emu::SetCapture
#define GetCapture gfx::win32emu::GetCapture
#define ReleaseCapture gfx::win32emu::ReleaseCapture
#define BringWindowToTop gfx::win32emu::BringWindowToTop
#define SetForegroundWindow gfx::win32emu::SetForegroundWindow
#define GetForegroundWindow gfx::win32emu::GetForegroundWindow

#define SendMessageW gfx::win32emu::SendMessageW
#define PostMessageW gfx::win32emu::PostMessageW
#define PeekMessageW gfx::win32emu::PeekMessageW
#define GetMessageW gfx::win32emu::GetMessageW
#define TranslateMessage gfx::win32emu::TranslateMessage
#define DispatchMessageW gfx::win32emu::DispatchMessageW
#define DefWindowProcW gfx::win32emu::DefWindowProcW
#define PostQuitMessage gfx::win32emu::PostQuitMessage

#define InvalidateRect gfx::win32emu::InvalidateRect
#define UpdateWindow gfx::win32emu::UpdateWindow

#endif
