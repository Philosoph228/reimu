#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace gfx {

class GfxVM final {
    GfxVM(const GfxVM&) = delete;
    GfxVM& operator=(const GfxVM&) = delete;

public:
	using WindowId = std::uint64_t;

	struct Point {
		double x = 0.0;
		double y = 0.0;
	};

	struct Rect {
		double x = 0.0;
		double y = 0.0;
		double width = 0.0;
		double height = 0.0;

		[[nodiscard]] bool Contains(Point point) const noexcept;
	};

	enum class PointerEventType : std::uint8_t {
		Move,
		Down,
		Up,
		Cancel
	};

	enum class KeyEventType : std::uint8_t {
		Down,
		Up
	};

	struct PointerEvent {
		PointerEventType type = PointerEventType::Move;
		Point screen;
		Point client;
		bool captured = false;
	};

	struct KeyEvent {
		KeyEventType type = KeyEventType::Down;
		std::uint32_t key = 0;
		bool shift = false;
		bool control = false;
		bool alt = false;
	};

	struct WindowSnapshot {
		WindowId id = 0;
		WindowId parent = 0;
		std::string name;
		Rect bounds;
		bool visible = false;
		bool enabled = true;
		std::uint64_t zOrder = 0;
	};

	struct TraceEvent {
		enum class Kind : std::uint8_t {
			Create,
			Destroy,
			Reparent,
			Move,
		Show,
		Focus,
		Capture,
		ReleaseCapture,
		Pointer,
		Key
		};

		Kind kind = Kind::Create;
		WindowId window = 0;
		PointerEvent pointer;
		KeyEvent key;
	};

	using PointerHandler = std::function<void(GfxVM&, WindowId, const PointerEvent&)>;
	using KeyHandler = std::function<void(GfxVM&, WindowId, const KeyEvent&)>;

    GfxVM() = default;
    ~GfxVM() = default;

	WindowId CreateVirtualWindow(
		std::string name,
		Rect bounds,
		WindowId parent = 0,
		PointerHandler pointerHandler = {},
		KeyHandler keyHandler = {});
	bool DestroyWindow(WindowId window);
	[[nodiscard]] bool IsWindow(WindowId window) const noexcept;
	bool SetParent(WindowId window, WindowId parent);

	bool SetWindowRect(WindowId window, Rect bounds);
	[[nodiscard]] std::optional<Rect> GetWindowRect(WindowId window) const noexcept;
	bool ShowWindow(WindowId window, bool visible = true);
	bool EnableWindow(WindowId window, bool enabled = true);
	bool BringToFront(WindowId window);

	[[nodiscard]] Point ClientToScreen(WindowId window, Point point) const noexcept;
	[[nodiscard]] Point ScreenToClient(WindowId window, Point point) const noexcept;
	[[nodiscard]] WindowId HitTest(Point screenPoint) const noexcept;

	bool SetFocus(WindowId window);
	void ClearFocus();
	[[nodiscard]] WindowId FocusWindow() const noexcept { return m_focus; }

	bool SetCapture(WindowId window);
	void ReleaseCapture();
	void LoseCapture();
	[[nodiscard]] WindowId CaptureWindow() const noexcept { return m_capture; }

	bool SendPointer(PointerEventType type, Point screenPoint);
	bool SendKey(KeyEvent event);
	[[nodiscard]] Point PointerPosition() const noexcept { return m_pointer; }

	[[nodiscard]] std::vector<WindowSnapshot> Snapshot() const;
	[[nodiscard]] const std::vector<TraceEvent>& Trace() const noexcept { return m_trace; }
	void ClearTrace() { m_trace.clear(); }

private:
	struct WindowRecord {
		WindowSnapshot state;
		PointerHandler pointerHandler;
		KeyHandler keyHandler;
	};

	WindowRecord* Find(WindowId window) noexcept;
	const WindowRecord* Find(WindowId window) const noexcept;
	WindowId TopLevelAncestor(WindowId window) const noexcept;
	WindowId HitTestChildren(WindowId parent, Point screenPoint) const noexcept;
	void TranslateDescendants(WindowId parent, double dx, double dy);
	void AppendTrace(TraceEvent event);
	bool DeliverPointer(WindowId window, PointerEvent event);

	std::vector<WindowRecord> m_windows;
	std::vector<TraceEvent> m_trace;
	WindowId m_nextWindowId = 1;
	std::uint64_t m_nextZOrder = 1;
	WindowId m_capture = 0;
	WindowId m_focus = 0;
	Point m_pointer;
};

} // namespace gfx

#include <gfx/GfxVM.inl>
