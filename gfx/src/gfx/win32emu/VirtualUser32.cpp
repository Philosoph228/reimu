#define GFX_WIN32EMU_IMPLEMENTATION
#include <gfx/win32emu/VirtualUser32.hpp>

#include <gfx/GfxVM.hpp>

#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cwchar>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace gfx::win32emu {

namespace {

thread_local VirtualWin32Context* g_currentContext = nullptr;

struct VirtualClass final {
	ATOM atom = 0;
	WNDCLASSEXW value{};
	std::wstring name;
};

struct VirtualWindow final {
	gfx::GfxVM::WindowId id = 0;
	HWND handle = nullptr;
	HWND parent = nullptr;
	ATOM classAtom = 0;
	std::wstring className;
	WNDPROC procedure = nullptr;
	HINSTANCE instance = nullptr;
	HMENU menu = nullptr;
	DWORD style = 0;
	DWORD extendedStyle = 0;
	LONG_PTR userData = 0;
	std::wstring title;
	bool visible = false;
};

void SetApiError(DWORD error) noexcept
{
	::SetLastError(error);
}

bool IsIntegerResource(LPCWSTR value) noexcept
{
	return (reinterpret_cast<std::uintptr_t>(value) >> 16u) == 0;
}

LPARAM PointParameter(double x, double y) noexcept
{
	return MAKELPARAM(static_cast<short>(x), static_cast<short>(y));
}

} // namespace

namespace {

bool IsBuiltInClass(LPCWSTR className, std::wstring_view expected) noexcept
{
	return className && !IsIntegerResource(className) &&
		_wcsicmp(className, expected.data()) == 0;
}

LRESULT CALLBACK VirtualStaticProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	return ::gfx::win32emu::DefWindowProcW(window, message, wParam, lParam);
}

LRESULT CALLBACK VirtualButtonProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_LBUTTONDOWN:
		(void)::gfx::win32emu::SetFocus(window);
		(void)::gfx::win32emu::SetCapture(window);
		(void)::gfx::win32emu::InvalidateRect(window, nullptr, FALSE);
		return 0;
	case WM_LBUTTONUP: {
		const bool wasCaptured = ::gfx::win32emu::GetCapture() == window;
		if (wasCaptured) (void)::gfx::win32emu::ReleaseCapture();
		RECT client{};
		const POINT point{
			static_cast<short>(LOWORD(lParam)),
			static_cast<short>(HIWORD(lParam))};
		if (wasCaptured && ::gfx::win32emu::GetClientRect(window, &client) &&
			point.x >= client.left && point.x < client.right &&
			point.y >= client.top && point.y < client.bottom) {
			const HWND parent = ::gfx::win32emu::GetParent(window);
			const int command = static_cast<int>(
				::gfx::win32emu::GetWindowLongPtrW(window, GWLP_ID));
			if (parent) {
				(void)::gfx::win32emu::SendMessageW(
					parent, WM_COMMAND, MAKEWPARAM(command, BN_CLICKED),
					reinterpret_cast<LPARAM>(window));
			}
		}
		(void)::gfx::win32emu::InvalidateRect(window, nullptr, FALSE);
		return 0;
	}
	case WM_KEYDOWN:
		if (wParam == VK_SPACE || wParam == VK_RETURN) {
			const HWND parent = ::gfx::win32emu::GetParent(window);
			const int command = static_cast<int>(
				::gfx::win32emu::GetWindowLongPtrW(window, GWLP_ID));
			if (parent) {
				(void)::gfx::win32emu::SendMessageW(
					parent, WM_COMMAND, MAKEWPARAM(command, BN_CLICKED),
					reinterpret_cast<LPARAM>(window));
			}
			return 0;
		}
		break;
	default:
		break;
	}
	return ::gfx::win32emu::DefWindowProcW(window, message, wParam, lParam);
}

} // namespace

struct VirtualWin32Context::Impl final {
	explicit Impl(gfx::GfxVM& value)
		: vm(value)
	{
	}

	gfx::GfxVM& vm;
	std::map<std::wstring, VirtualClass, std::less<>> classes;
	std::map<ATOM, std::wstring> classAtoms;
	std::unordered_map<HWND, std::unique_ptr<VirtualWindow>> windows;
	std::unordered_map<gfx::GfxVM::WindowId, HWND> windowsById;
	std::deque<MSG> messages;
	std::mutex messageMutex;
	std::condition_variable messageReady;
	ATOM nextAtom = 0xC000;
	DWORD nextMessageTime = 1;
	HWND foreground = nullptr;

	VirtualWindow* Find(HWND window) noexcept
	{
		const auto found = windows.find(window);
		return found == windows.end() ? nullptr : found->second.get();
	}

	const VirtualWindow* Find(HWND window) const noexcept
	{
		return const_cast<Impl*>(this)->Find(window);
	}

	HWND HandleForId(gfx::GfxVM::WindowId id) const noexcept
	{
		const auto found = windowsById.find(id);
		return found == windowsById.end() ? nullptr : found->second;
	}

	const VirtualClass* FindClass(LPCWSTR name) const noexcept
	{
		if (!name) return nullptr;
		if (IsIntegerResource(name)) {
			const ATOM atom = LOWORD(reinterpret_cast<std::uintptr_t>(name));
			const auto atomEntry = classAtoms.find(atom);
			if (atomEntry == classAtoms.end()) return nullptr;
			const auto found = classes.find(atomEntry->second);
			return found == classes.end() ? nullptr : &found->second;
		}
		const auto found = classes.find(name);
		return found == classes.end() ? nullptr : &found->second;
	}

	gfx::GfxVM::Rect AbsoluteBounds(HWND parent, int x, int y, int width, int height) const noexcept
	{
		double absoluteX = static_cast<double>(x);
		double absoluteY = static_cast<double>(y);
		if (const VirtualWindow* parentWindow = Find(parent)) {
			if (const auto parentBounds = vm.GetWindowRect(parentWindow->id)) {
				absoluteX += parentBounds->x;
				absoluteY += parentBounds->y;
			}
		}
		return {
			absoluteX,
			absoluteY,
			static_cast<double>(std::max(0, width)),
			static_cast<double>(std::max(0, height))
		};
	}

	bool MessageMatches(const MSG& message, HWND window, UINT minimum, UINT maximum) const noexcept
	{
		if (message.message == WM_QUIT) return true;
		if (window && message.hwnd != window) return false;
		if (minimum == 0 && maximum == 0) return true;
		return message.message >= minimum && message.message <= maximum;
	}

	void Queue(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		MSG value{};
		value.hwnd = window;
		value.message = message;
		value.wParam = wParam;
		value.lParam = lParam;
		value.time = nextMessageTime++;
		const gfx::GfxVM::Point pointer = vm.PointerPosition();
		value.pt = { static_cast<LONG>(pointer.x), static_cast<LONG>(pointer.y) };
		{
			const std::lock_guard lock(messageMutex);
			messages.push_back(value);
		}
		messageReady.notify_one();
	}
};

class VirtualUser32Access final {
public:
	static VirtualWin32Context::Impl* Current() noexcept
	{
		return g_currentContext ? g_currentContext->m_impl.get() : nullptr;
	}
};

VirtualWin32Context::VirtualWin32Context(gfx::GfxVM& virtualMachine)
	: m_impl(std::make_unique<Impl>(virtualMachine))
{
}

VirtualWin32Context::~VirtualWin32Context()
{
	if (g_currentContext == this) g_currentContext = nullptr;
}

gfx::GfxVM& VirtualWin32Context::VirtualMachine() noexcept
{
	return m_impl->vm;
}

std::vector<VirtualWindowSnapshot> VirtualWin32Context::Snapshot() const
{
	std::vector<VirtualWindowSnapshot> result;
	const auto vmSnapshot = m_impl->vm.Snapshot();
	result.reserve(vmSnapshot.size());
	for (const gfx::GfxVM::WindowSnapshot& state : vmSnapshot) {
		const HWND handle = m_impl->HandleForId(state.id);
		const VirtualWindow* window = m_impl->Find(handle);
		if (!window) continue;
		VirtualWindowSnapshot snapshot;
		snapshot.handle = handle;
		snapshot.parent = window->parent;
		snapshot.bounds = {
			static_cast<LONG>(state.bounds.x),
			static_cast<LONG>(state.bounds.y),
			static_cast<LONG>(state.bounds.x + state.bounds.width),
			static_cast<LONG>(state.bounds.y + state.bounds.height)};
		snapshot.className = window->className;
		snapshot.text = window->title;
		snapshot.style = window->style;
		snapshot.extendedStyle = window->extendedStyle;
		snapshot.visible = state.visible;
		snapshot.focused = m_impl->vm.FocusWindow() == state.id;
		snapshot.captured = m_impl->vm.CaptureWindow() == state.id;
		result.push_back(std::move(snapshot));
	}
	return result;
}

ScopedVirtualWin32Context::ScopedVirtualWin32Context(VirtualWin32Context& context) noexcept
	: m_previous(std::exchange(g_currentContext, &context))
{
}

ScopedVirtualWin32Context::~ScopedVirtualWin32Context()
{
	g_currentContext = m_previous;
}

VirtualWin32Context* CurrentVirtualWin32Context() noexcept
{
	return g_currentContext;
}

ATOM WINAPI RegisterClassExW(const WNDCLASSEXW* windowClass)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !windowClass || windowClass->cbSize < sizeof(WNDCLASSEXW) ||
		!windowClass->lpszClassName || IsIntegerResource(windowClass->lpszClassName) ||
		!windowClass->lpfnWndProc) {
		SetApiError(ERROR_INVALID_PARAMETER);
		return 0;
	}
	const std::wstring name(windowClass->lpszClassName);
	if (context->classes.contains(name)) {
		SetApiError(ERROR_CLASS_ALREADY_EXISTS);
		return 0;
	}
	VirtualClass registered;
	registered.atom = context->nextAtom++;
	registered.value = *windowClass;
	registered.name = name;
	registered.value.lpszClassName = registered.name.c_str();
	const ATOM atom = registered.atom;
	context->classAtoms.emplace(atom, name);
	context->classes.emplace(name, std::move(registered));
	SetApiError(ERROR_SUCCESS);
	return atom;
}

BOOL WINAPI UnregisterClassW(LPCWSTR className, HINSTANCE)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !className) {
		SetApiError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}
	const VirtualClass* registered = context->FindClass(className);
	if (!registered) {
		SetApiError(ERROR_CLASS_DOES_NOT_EXIST);
		return FALSE;
	}
	const std::wstring name = registered->name;
	for (const auto& [handle, window] : context->windows) {
		(void)handle;
		if (window && window->classAtom == registered->atom) {
			SetApiError(ERROR_CLASS_HAS_WINDOWS);
			return FALSE;
		}
	}
	context->classAtoms.erase(registered->atom);
	context->classes.erase(name);
	SetApiError(ERROR_SUCCESS);
	return TRUE;
}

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
	LPVOID parameter)
{
	auto* context = VirtualUser32Access::Current();
	if (!context) {
		SetApiError(ERROR_INVALID_STATE);
		return nullptr;
	}
	const VirtualClass* registered = context->FindClass(className);
	const bool builtInStatic = IsBuiltInClass(className, L"STATIC");
	const bool builtInButton = IsBuiltInClass(className, L"BUTTON");
	if ((!registered && !builtInStatic && !builtInButton) || (parent && !context->Find(parent))) {
		SetApiError((registered || builtInStatic || builtInButton)
			? ERROR_INVALID_WINDOW_HANDLE : ERROR_CANNOT_FIND_WND_CLASS);
		return nullptr;
	}

	auto window = std::make_unique<VirtualWindow>();
	window->handle = reinterpret_cast<HWND>(window.get());
	window->parent = parent;
	window->classAtom = registered ? registered->atom : 0;
	window->className = registered ? registered->name : std::wstring(className);
	window->procedure = registered ? registered->value.lpfnWndProc
		: (builtInButton ? VirtualButtonProc : VirtualStaticProc);
	window->instance = instance;
	window->menu = menu;
	window->style = style;
	window->extendedStyle = extendedStyle;
	window->title = windowName ? windowName : L"";
	window->visible = (style & WS_VISIBLE) != 0;
	const HWND handle = window->handle;
	const gfx::GfxVM::WindowId parentId = parent ? context->Find(parent)->id : 0;
	const gfx::GfxVM::Rect bounds = context->AbsoluteBounds(parent, x, y, width, height);
	window->id = context->vm.CreateVirtualWindow(
		"win32emu.window",
		bounds,
		parentId,
		[handle](gfx::GfxVM&, gfx::GfxVM::WindowId, const gfx::GfxVM::PointerEvent& event) {
			UINT message = WM_MOUSEMOVE;
			WPARAM keys = 0;
			switch (event.type) {
			case gfx::GfxVM::PointerEventType::Down:
				message = WM_LBUTTONDOWN;
				keys = MK_LBUTTON;
				break;
			case gfx::GfxVM::PointerEventType::Up:
				message = WM_LBUTTONUP;
				break;
			case gfx::GfxVM::PointerEventType::Cancel:
				(void)gfx::win32emu::SendMessageW(handle, WM_CANCELMODE, 0, 0);
				return;
			case gfx::GfxVM::PointerEventType::Move:
				if (event.captured) keys = MK_LBUTTON;
				break;
			}
			(void)gfx::win32emu::SendMessageW(
				handle, message, keys, PointParameter(event.client.x, event.client.y));
		},
		[handle](gfx::GfxVM&, gfx::GfxVM::WindowId, const gfx::GfxVM::KeyEvent& event) {
			(void)gfx::win32emu::SendMessageW(
				handle,
				event.type == gfx::GfxVM::KeyEventType::Down ? WM_KEYDOWN : WM_KEYUP,
				event.key,
				0);
		});
	if (!window->id) {
		SetApiError(ERROR_NOT_ENOUGH_MEMORY);
		return nullptr;
	}
	context->windowsById.emplace(window->id, handle);
	context->windows.emplace(handle, std::move(window));

	CREATESTRUCTW create{};
	create.lpCreateParams = parameter;
	create.hInstance = instance;
	create.hMenu = menu;
	create.hwndParent = parent;
	create.cy = height;
	create.cx = width;
	create.y = y;
	create.x = x;
	create.style = static_cast<LONG>(style);
	create.lpszName = windowName;
	create.lpszClass = className;
	create.dwExStyle = extendedStyle;
	if (!::gfx::win32emu::SendMessageW(handle, WM_NCCREATE, 0, reinterpret_cast<LPARAM>(&create)) ||
		::gfx::win32emu::SendMessageW(handle, WM_CREATE, 0, reinterpret_cast<LPARAM>(&create)) == -1) {
		(void)::gfx::win32emu::DestroyWindow(handle);
		SetApiError(ERROR_INVALID_DATA);
		return nullptr;
	}
	(void)context->vm.ShowWindow(handle ? context->Find(handle)->id : 0, (style & WS_VISIBLE) != 0);
	SetApiError(ERROR_SUCCESS);
	return handle;
}

BOOL WINAPI DestroyWindow(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record) {
		SetApiError(ERROR_INVALID_WINDOW_HANDLE);
		return FALSE;
	}
	std::vector<HWND> children;
	for (const auto& [handle, candidate] : context->windows) {
		if (candidate && candidate->parent == window) children.push_back(handle);
	}
	(void)::gfx::win32emu::SendMessageW(window, WM_DESTROY, 0, 0);
	for (HWND child : children) (void)::gfx::win32emu::DestroyWindow(child);
	(void)::gfx::win32emu::SendMessageW(window, WM_NCDESTROY, 0, 0);
	const gfx::GfxVM::WindowId id = record->id;
	if (context->foreground == window) context->foreground = nullptr;
	(void)context->vm.DestroyWindow(id);
	context->windowsById.erase(id);
	context->windows.erase(window);
	SetApiError(ERROR_SUCCESS);
	return TRUE;
}

BOOL WINAPI IsWindow(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	return context && context->Find(window) ? TRUE : FALSE;
}

BOOL WINAPI ShowWindow(HWND window, int command)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record) return FALSE;
	const bool wasVisible = record->visible;
	const bool visible = command != SW_HIDE;
	record->visible = visible;
	(void)context->vm.ShowWindow(record->id, visible);
	(void)::gfx::win32emu::SendMessageW(window, WM_SHOWWINDOW, visible ? TRUE : FALSE, 0);
	return wasVisible ? TRUE : FALSE;
}

BOOL WINAPI SetWindowPos(
	HWND window,
	HWND insertAfter,
	int x,
	int y,
	int width,
	int height,
	UINT flags)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record) {
		SetApiError(ERROR_INVALID_WINDOW_HANDLE);
		return FALSE;
	}
	const auto current = context->vm.GetWindowRect(record->id);
	if (!current) return FALSE;
	WINDOWPOS position{};
	position.hwnd = window;
	position.hwndInsertAfter = insertAfter;
	position.x = x;
	position.y = y;
	position.cx = width;
	position.cy = height;
	position.flags = flags;
	(void)::gfx::win32emu::SendMessageW(
		window, WM_WINDOWPOSCHANGING, 0, reinterpret_cast<LPARAM>(&position));
	double currentRelativeX = current->x;
	double currentRelativeY = current->y;
	if (const VirtualWindow* parent = context->Find(record->parent)) {
		if (const auto parentBounds = context->vm.GetWindowRect(parent->id)) {
			currentRelativeX -= parentBounds->x;
			currentRelativeY -= parentBounds->y;
		}
	}
	const gfx::GfxVM::Rect requested = context->AbsoluteBounds(
		record->parent,
		(position.flags & SWP_NOMOVE) ? static_cast<int>(currentRelativeX) : position.x,
		(position.flags & SWP_NOMOVE) ? static_cast<int>(currentRelativeY) : position.y,
		(position.flags & SWP_NOSIZE) ? static_cast<int>(current->width) : position.cx,
		(position.flags & SWP_NOSIZE) ? static_cast<int>(current->height) : position.cy);
	(void)context->vm.SetWindowRect(record->id, requested);
	if (!(position.flags & SWP_NOZORDER) && (insertAfter == HWND_TOP || insertAfter == HWND_TOPMOST)) {
		(void)context->vm.BringToFront(record->id);
	}
	if (position.flags & SWP_SHOWWINDOW) (void)::gfx::win32emu::ShowWindow(window, SW_SHOW);
	if (position.flags & SWP_HIDEWINDOW) (void)::gfx::win32emu::ShowWindow(window, SW_HIDE);
	(void)::gfx::win32emu::SendMessageW(window, WM_MOVE, 0, PointParameter(requested.x, requested.y));
	(void)::gfx::win32emu::SendMessageW(window, WM_SIZE, SIZE_RESTORED,
		MAKELPARAM(static_cast<WORD>(requested.width), static_cast<WORD>(requested.height)));
	(void)::gfx::win32emu::SendMessageW(
		window, WM_WINDOWPOSCHANGED, 0, reinterpret_cast<LPARAM>(&position));
	SetApiError(ERROR_SUCCESS);
	return TRUE;
}

BOOL WINAPI MoveWindow(HWND window, int x, int y, int width, int height, BOOL repaint)
{
	if (!::gfx::win32emu::SetWindowPos(
		window, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE)) return FALSE;
	if (repaint) (void)::gfx::win32emu::InvalidateRect(window, nullptr, TRUE);
	return TRUE;
}

BOOL WINAPI GetWindowRect(HWND window, LPRECT rect)
{
	auto* context = VirtualUser32Access::Current();
	const VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record || !rect) {
		SetApiError(record ? ERROR_INVALID_PARAMETER : ERROR_INVALID_WINDOW_HANDLE);
		return FALSE;
	}
	const auto bounds = context->vm.GetWindowRect(record->id);
	if (!bounds) return FALSE;
	*rect = {
		static_cast<LONG>(bounds->x), static_cast<LONG>(bounds->y),
		static_cast<LONG>(bounds->x + bounds->width),
		static_cast<LONG>(bounds->y + bounds->height)
	};
	return TRUE;
}

BOOL WINAPI GetClientRect(HWND window, LPRECT rect)
{
	RECT bounds{};
	if (!rect || !::gfx::win32emu::GetWindowRect(window, &bounds)) return FALSE;
	*rect = { 0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top };
	return TRUE;
}

BOOL WINAPI ClientToScreen(HWND window, LPPOINT point)
{
	auto* context = VirtualUser32Access::Current();
	const VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record || !point) return FALSE;
	const gfx::GfxVM::Point converted = context->vm.ClientToScreen(
		record->id, { static_cast<double>(point->x), static_cast<double>(point->y) });
	point->x = static_cast<LONG>(converted.x);
	point->y = static_cast<LONG>(converted.y);
	return TRUE;
}

BOOL WINAPI ScreenToClient(HWND window, LPPOINT point)
{
	auto* context = VirtualUser32Access::Current();
	const VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record || !point) return FALSE;
	const gfx::GfxVM::Point converted = context->vm.ScreenToClient(
		record->id, { static_cast<double>(point->x), static_cast<double>(point->y) });
	point->x = static_cast<LONG>(converted.x);
	point->y = static_cast<LONG>(converted.y);
	return TRUE;
}

HWND WINAPI GetParent(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	const VirtualWindow* record = context ? context->Find(window) : nullptr;
	return record ? record->parent : nullptr;
}

HWND WINAPI SetParent(HWND window, HWND parent)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record || (parent && !context->Find(parent))) {
		SetApiError(ERROR_INVALID_WINDOW_HANDLE);
		return nullptr;
	}
	const HWND previous = record->parent;
	if (previous == parent) {
		SetApiError(ERROR_SUCCESS);
		return previous;
	}
	const gfx::GfxVM::WindowId parentId = parent ? context->Find(parent)->id : 0;
	if (!context->vm.SetParent(record->id, parentId)) {
		SetApiError(ERROR_INVALID_PARAMETER);
		return nullptr;
	}
	record->parent = parent;
	SetApiError(ERROR_SUCCESS);
	return previous;
}

LRESULT WINAPI DefWindowProcW(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	switch (message) {
	case WM_NCCREATE:
		return TRUE;
	case WM_CLOSE:
		return ::gfx::win32emu::DestroyWindow(window);
	case WM_SETTEXT:
		if (!record) return FALSE;
		record->title = lParam ? reinterpret_cast<LPCWSTR>(lParam) : L"";
		return TRUE;
	case WM_GETTEXTLENGTH:
		return record ? static_cast<LRESULT>(record->title.size()) : 0;
	case WM_GETTEXT:
		if (!record || !lParam || wParam == 0) return 0;
		wcsncpy_s(reinterpret_cast<LPWSTR>(lParam), static_cast<std::size_t>(wParam),
			record->title.c_str(), _TRUNCATE);
		return static_cast<LRESULT>(wcslen(reinterpret_cast<LPCWSTR>(lParam)));
	default:
		return 0;
	}
}

LRESULT WINAPI SendMessageW(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record || !record->procedure) {
		SetApiError(ERROR_INVALID_WINDOW_HANDLE);
		return 0;
	}
	return record->procedure(window, message, wParam, lParam);
}

BOOL WINAPI SetWindowTextW(HWND window, LPCWSTR text)
{
	return ::gfx::win32emu::SendMessageW(
		window, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(text)) ? TRUE : FALSE;
}

int WINAPI GetWindowTextW(HWND window, LPWSTR text, int maximumCount)
{
	if (maximumCount <= 0) return 0;
	return static_cast<int>(::gfx::win32emu::SendMessageW(
		window, WM_GETTEXT, static_cast<WPARAM>(maximumCount), reinterpret_cast<LPARAM>(text)));
}

int WINAPI GetWindowTextLengthW(HWND window)
{
	return static_cast<int>(::gfx::win32emu::SendMessageW(window, WM_GETTEXTLENGTH, 0, 0));
}

LONG_PTR WINAPI GetWindowLongPtrW(HWND window, int index)
{
	auto* context = VirtualUser32Access::Current();
	const VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record) return 0;
	switch (index) {
	case GWLP_USERDATA: return record->userData;
	case GWLP_WNDPROC: return reinterpret_cast<LONG_PTR>(record->procedure);
	case GWLP_HINSTANCE: return reinterpret_cast<LONG_PTR>(record->instance);
	case GWLP_ID: return reinterpret_cast<LONG_PTR>(record->menu);
	case GWL_STYLE: return static_cast<LONG_PTR>(record->style);
	case GWL_EXSTYLE: return static_cast<LONG_PTR>(record->extendedStyle);
	default:
		SetApiError(ERROR_INVALID_INDEX);
		return 0;
	}
}

LONG_PTR WINAPI SetWindowLongPtrW(HWND window, int index, LONG_PTR value)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record) return 0;
	LONG_PTR previous = 0;
	switch (index) {
	case GWLP_USERDATA:
		previous = std::exchange(record->userData, value);
		break;
	case GWLP_WNDPROC:
		previous = reinterpret_cast<LONG_PTR>(record->procedure);
		record->procedure = reinterpret_cast<WNDPROC>(value);
		break;
	case GWL_STYLE:
		previous = static_cast<LONG_PTR>(record->style);
		record->style = static_cast<DWORD>(value);
		break;
	case GWL_EXSTYLE:
		previous = static_cast<LONG_PTR>(record->extendedStyle);
		record->extendedStyle = static_cast<DWORD>(value);
		break;
	default:
		SetApiError(ERROR_INVALID_INDEX);
		break;
	}
	return previous;
}

HWND WINAPI SetFocus(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (window && !record) return nullptr;
	const HWND previous = context ? context->HandleForId(context->vm.FocusWindow()) : nullptr;
	if (previous == window) return previous;
	if (previous) (void)::gfx::win32emu::SendMessageW(
		previous, WM_KILLFOCUS, reinterpret_cast<WPARAM>(window), 0);
	if (window) {
		(void)context->vm.SetFocus(record->id);
		(void)::gfx::win32emu::SendMessageW(
			window, WM_SETFOCUS, reinterpret_cast<WPARAM>(previous), 0);
	}
	else if (context) {
		context->vm.ClearFocus();
	}
	return previous;
}

HWND WINAPI GetFocus()
{
	auto* context = VirtualUser32Access::Current();
	return context ? context->HandleForId(context->vm.FocusWindow()) : nullptr;
}

HWND WINAPI SetCapture(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	if (!record) return nullptr;
	const HWND previous = context->HandleForId(context->vm.CaptureWindow());
	(void)context->vm.SetCapture(record->id);
	if (previous && previous != window) {
		(void)::gfx::win32emu::SendMessageW(
			previous, WM_CAPTURECHANGED, 0, reinterpret_cast<LPARAM>(window));
	}
	return previous;
}

HWND WINAPI GetCapture()
{
	auto* context = VirtualUser32Access::Current();
	return context ? context->HandleForId(context->vm.CaptureWindow()) : nullptr;
}

BOOL WINAPI ReleaseCapture()
{
	auto* context = VirtualUser32Access::Current();
	if (!context) return FALSE;
	const HWND previous = context->HandleForId(context->vm.CaptureWindow());
	context->vm.ReleaseCapture();
	if (previous) (void)::gfx::win32emu::SendMessageW(previous, WM_CAPTURECHANGED, 0, 0);
	return TRUE;
}

BOOL WINAPI BringWindowToTop(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	VirtualWindow* record = context ? context->Find(window) : nullptr;
	return record && context->vm.BringToFront(record->id) ? TRUE : FALSE;
}

BOOL WINAPI SetForegroundWindow(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !context->Find(window)) return FALSE;
	context->foreground = window;
	(void)::gfx::win32emu::BringWindowToTop(window);
	(void)::gfx::win32emu::SetFocus(window);
	return TRUE;
}

HWND WINAPI GetForegroundWindow()
{
	auto* context = VirtualUser32Access::Current();
	return context ? context->foreground : nullptr;
}

BOOL WINAPI PostMessageW(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || (window && !context->Find(window))) return FALSE;
	context->Queue(window, message, wParam, lParam);
	return TRUE;
}

BOOL WINAPI PeekMessageW(LPMSG message, HWND window, UINT minimum, UINT maximum, UINT removeMessage)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !message) return FALSE;
	const std::lock_guard lock(context->messageMutex);
	const auto found = std::find_if(context->messages.begin(), context->messages.end(),
		[&](const MSG& value) { return context->MessageMatches(value, window, minimum, maximum); });
	if (found == context->messages.end()) return FALSE;
	*message = *found;
	if (removeMessage & PM_REMOVE) context->messages.erase(found);
	return TRUE;
}

BOOL WINAPI GetMessageW(LPMSG message, HWND window, UINT minimum, UINT maximum)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !message) return -1;
	std::unique_lock lock(context->messageMutex);
	context->messageReady.wait(lock, [&] {
		return std::any_of(context->messages.begin(), context->messages.end(),
			[&](const MSG& value) { return context->MessageMatches(value, window, minimum, maximum); });
	});
	const auto found = std::find_if(context->messages.begin(), context->messages.end(),
		[&](const MSG& value) { return context->MessageMatches(value, window, minimum, maximum); });
	*message = *found;
	context->messages.erase(found);
	return message->message == WM_QUIT ? FALSE : TRUE;
}

BOOL WINAPI TranslateMessage(const MSG*)
{
	return FALSE;
}

LRESULT WINAPI DispatchMessageW(const MSG* message)
{
	if (!message || message->message == WM_QUIT) return 0;
	return ::gfx::win32emu::SendMessageW(
		message->hwnd, message->message, message->wParam, message->lParam);
}

void WINAPI PostQuitMessage(int exitCode)
{
	if (auto* context = VirtualUser32Access::Current()) {
		context->Queue(nullptr, WM_QUIT, static_cast<WPARAM>(exitCode), 0);
	}
}

BOOL WINAPI InvalidateRect(HWND window, const RECT*, BOOL erase)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !context->Find(window)) return FALSE;
	return ::gfx::win32emu::PostMessageW(window, WM_PAINT, erase ? TRUE : FALSE, 0);
}

BOOL WINAPI UpdateWindow(HWND window)
{
	auto* context = VirtualUser32Access::Current();
	if (!context || !context->Find(window)) return FALSE;
	(void)::gfx::win32emu::SendMessageW(window, WM_PAINT, 0, 0);
	return TRUE;
}

} // namespace gfx::win32emu
