#pragma once

#include <algorithm>
#include <utility>

namespace gfx {

inline bool GfxVM::Rect::Contains(Point point) const noexcept
{
	return width > 0.0 && height > 0.0 &&
		point.x >= x && point.y >= y && point.x < x + width && point.y < y + height;
}

inline GfxVM::WindowRecord* GfxVM::Find(WindowId window) noexcept
{
	const auto found = std::find_if(m_windows.begin(), m_windows.end(),
		[window](const WindowRecord& value) { return value.state.id == window; });
	return found == m_windows.end() ? nullptr : &*found;
}

inline const GfxVM::WindowRecord* GfxVM::Find(WindowId window) const noexcept
{
	return const_cast<GfxVM*>(this)->Find(window);
}

inline void GfxVM::AppendTrace(TraceEvent event)
{
	m_trace.push_back(std::move(event));
}

inline GfxVM::WindowId GfxVM::CreateVirtualWindow(
	std::string name,
	Rect bounds,
	WindowId parent,
	PointerHandler pointerHandler,
	KeyHandler keyHandler)
{
	if (parent != 0 && !IsWindow(parent)) return 0;
	const WindowId id = m_nextWindowId++;
	WindowRecord record;
	record.state = { id, parent, std::move(name), bounds, true, true, m_nextZOrder++ };
	record.pointerHandler = std::move(pointerHandler);
	record.keyHandler = std::move(keyHandler);
	m_windows.push_back(std::move(record));
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Create;
	trace.window = id;
	AppendTrace(std::move(trace));
	return id;
}

inline bool GfxVM::IsWindow(WindowId window) const noexcept
{
	return window != 0 && Find(window) != nullptr;
}

inline bool GfxVM::DestroyWindow(WindowId window)
{
	if (!IsWindow(window)) return false;
	std::vector<WindowId> children;
	for (const WindowRecord& candidate : m_windows) {
		if (candidate.state.parent == window) children.push_back(candidate.state.id);
	}
	for (WindowId child : children) (void)DestroyWindow(child);
	if (m_capture == window) LoseCapture();
	if (m_focus == window) ClearFocus();
	std::erase_if(m_windows, [window](const WindowRecord& value) { return value.state.id == window; });
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Destroy;
	trace.window = window;
	AppendTrace(std::move(trace));
	return true;
}

inline bool GfxVM::SetParent(WindowId window, WindowId parent)
{
	WindowRecord* record = Find(window);
	if (!record || window == parent || (parent != 0 && !IsWindow(parent))) return false;

	// A parent must never be one of the window's descendants. Validate the
	// complete prospective chain before publishing the new relationship.
	for (WindowId ancestor = parent; ancestor != 0;) {
		if (ancestor == window) return false;
		const WindowRecord* ancestorRecord = Find(ancestor);
		if (!ancestorRecord) return false;
		ancestor = ancestorRecord->state.parent;
	}

	if (record->state.parent == parent) return true;
	record->state.parent = parent;
	record->state.zOrder = m_nextZOrder++;
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Reparent;
	trace.window = window;
	AppendTrace(std::move(trace));
	return true;
}

inline void GfxVM::TranslateDescendants(WindowId parent, double dx, double dy)
{
	std::vector<WindowId> children;
	for (WindowRecord& candidate : m_windows) {
		if (candidate.state.parent != parent) continue;
		candidate.state.bounds.x += dx;
		candidate.state.bounds.y += dy;
		children.push_back(candidate.state.id);
	}
	for (WindowId child : children) TranslateDescendants(child, dx, dy);
}

inline bool GfxVM::SetWindowRect(WindowId window, Rect bounds)
{
	WindowRecord* record = Find(window);
	if (!record || bounds.width < 0.0 || bounds.height < 0.0) return false;
	const double dx = bounds.x - record->state.bounds.x;
	const double dy = bounds.y - record->state.bounds.y;
	record->state.bounds = bounds;
	if (dx != 0.0 || dy != 0.0) TranslateDescendants(window, dx, dy);
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Move;
	trace.window = window;
	AppendTrace(std::move(trace));
	return true;
}

inline std::optional<GfxVM::Rect> GfxVM::GetWindowRect(WindowId window) const noexcept
{
	const WindowRecord* record = Find(window);
	return record ? std::optional<Rect>(record->state.bounds) : std::nullopt;
}

inline bool GfxVM::ShowWindow(WindowId window, bool visible)
{
	WindowRecord* record = Find(window);
	if (!record) return false;
	record->state.visible = visible;
	if (!visible) {
		if (m_capture == window) LoseCapture();
		if (m_focus == window) ClearFocus();
	}
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Show;
	trace.window = window;
	AppendTrace(std::move(trace));
	return true;
}

inline bool GfxVM::EnableWindow(WindowId window, bool enabled)
{
	WindowRecord* record = Find(window);
	if (!record) return false;
	record->state.enabled = enabled;
	if (!enabled) {
		if (m_capture == window) LoseCapture();
		if (m_focus == window) ClearFocus();
	}
	return true;
}

inline GfxVM::WindowId GfxVM::TopLevelAncestor(WindowId window) const noexcept
{
	const WindowRecord* record = Find(window);
	if (!record) return 0;
	while (record->state.parent != 0) {
		const WindowRecord* parent = Find(record->state.parent);
		if (!parent) break;
		record = parent;
	}
	return record->state.id;
}

inline bool GfxVM::BringToFront(WindowId window)
{
	WindowRecord* record = Find(TopLevelAncestor(window));
	if (!record) return false;
	record->state.zOrder = m_nextZOrder++;
	return true;
}

inline GfxVM::Point GfxVM::ClientToScreen(WindowId window, Point point) const noexcept
{
	const WindowRecord* record = Find(window);
	if (!record) return point;
	point.x += record->state.bounds.x;
	point.y += record->state.bounds.y;
	return point;
}

inline GfxVM::Point GfxVM::ScreenToClient(WindowId window, Point point) const noexcept
{
	const WindowRecord* record = Find(window);
	if (!record) return point;
	point.x -= record->state.bounds.x;
	point.y -= record->state.bounds.y;
	return point;
}

inline GfxVM::WindowId GfxVM::HitTestChildren(WindowId parent, Point screenPoint) const noexcept
{
	std::vector<const WindowRecord*> children;
	for (const WindowRecord& candidate : m_windows) {
		if (candidate.state.parent == parent && candidate.state.visible && candidate.state.enabled &&
			candidate.state.bounds.Contains(screenPoint)) children.push_back(&candidate);
	}
	std::ranges::sort(children, [](const WindowRecord* left, const WindowRecord* right) {
		return left->state.zOrder > right->state.zOrder;
	});
	if (children.empty()) return 0;
	const WindowRecord* child = children.front();
	if (const WindowId nested = HitTestChildren(child->state.id, screenPoint)) return nested;
	return child->state.id;
}

inline GfxVM::WindowId GfxVM::HitTest(Point screenPoint) const noexcept
{
	std::vector<const WindowRecord*> roots;
	for (const WindowRecord& candidate : m_windows) {
		if (candidate.state.parent == 0 && candidate.state.visible && candidate.state.enabled &&
			candidate.state.bounds.Contains(screenPoint)) roots.push_back(&candidate);
	}
	std::ranges::sort(roots, [](const WindowRecord* left, const WindowRecord* right) {
		return left->state.zOrder > right->state.zOrder;
	});
	if (roots.empty()) return 0;
	const WindowRecord* root = roots.front();
	if (const WindowId child = HitTestChildren(root->state.id, screenPoint)) return child;
	return root->state.id;
}

inline bool GfxVM::SetFocus(WindowId window)
{
	const WindowRecord* record = Find(window);
	if (!record || !record->state.visible || !record->state.enabled) return false;
	if (m_focus == window) return true;
	m_focus = window;
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Focus;
	trace.window = window;
	AppendTrace(std::move(trace));
	return true;
}

inline void GfxVM::ClearFocus()
{
	if (m_focus == 0) return;
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Focus;
	trace.window = 0;
	AppendTrace(std::move(trace));
	m_focus = 0;
}

inline bool GfxVM::SetCapture(WindowId window)
{
	const WindowRecord* record = Find(window);
	if (!record || !record->state.visible || !record->state.enabled) return false;
	m_capture = window;
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Capture;
	trace.window = window;
	AppendTrace(std::move(trace));
	return true;
}

inline void GfxVM::ReleaseCapture()
{
	if (m_capture == 0) return;
	const WindowId released = std::exchange(m_capture, 0);
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::ReleaseCapture;
	trace.window = released;
	AppendTrace(std::move(trace));
}

inline void GfxVM::LoseCapture()
{
	if (m_capture == 0) return;
	const WindowId target = std::exchange(m_capture, 0);
	PointerEvent event;
	event.type = PointerEventType::Cancel;
	event.screen = m_pointer;
	event.client = ScreenToClient(target, m_pointer);
	event.captured = true;
	(void)DeliverPointer(target, event);
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::ReleaseCapture;
	trace.window = target;
	AppendTrace(std::move(trace));
}

inline bool GfxVM::DeliverPointer(WindowId window, PointerEvent event)
{
	WindowRecord* record = Find(window);
	if (!record || !record->state.visible || !record->state.enabled) return false;
	const PointerHandler handler = record->pointerHandler;
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Pointer;
	trace.window = window;
	trace.pointer = event;
	AppendTrace(std::move(trace));
	if (handler) handler(*this, window, event);
	return true;
}

inline bool GfxVM::SendPointer(PointerEventType type, Point screenPoint)
{
	m_pointer = screenPoint;
	WindowId target = m_capture;
	const bool captured = target != 0;
	if (!target) target = HitTest(screenPoint);
	if (!target) {
		if (type == PointerEventType::Down) ClearFocus();
		return false;
	}
	if (type == PointerEventType::Down) {
		(void)BringToFront(target);
		(void)SetFocus(target);
	}
	PointerEvent event;
	event.type = type;
	event.screen = screenPoint;
	event.client = ScreenToClient(target, screenPoint);
	event.captured = captured;
	return DeliverPointer(target, event);
}

inline bool GfxVM::SendKey(KeyEvent event)
{
	WindowRecord* record = Find(m_focus);
	if (!record || !record->state.visible || !record->state.enabled) return false;
	const KeyHandler handler = record->keyHandler;
	TraceEvent trace;
	trace.kind = TraceEvent::Kind::Key;
	trace.window = record->state.id;
	trace.key = event;
	AppendTrace(std::move(trace));
	if (handler) handler(*this, record->state.id, event);
	return true;
}

inline std::vector<GfxVM::WindowSnapshot> GfxVM::Snapshot() const
{
	std::vector<WindowSnapshot> result;
	result.reserve(m_windows.size());
	for (const WindowRecord& value : m_windows) result.push_back(value.state);
	std::ranges::sort(result, [](const WindowSnapshot& left, const WindowSnapshot& right) {
		return left.zOrder < right.zOrder;
	});
	return result;
}


} // namespace gfx
