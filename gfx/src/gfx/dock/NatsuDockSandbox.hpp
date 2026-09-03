#pragma once

#include <gfx/GfxVM.hpp>

#include <common/DockInteraction.hpp>
#include <common/DockLayoutEngine.hpp>

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string_view>
#include <vector>

namespace gfx::dock {

// A deterministic, HWND-free host for Natsu's real dock model/controller/input
// state machine. It deliberately models behavior rather than pixels: a renderer
// can consume PaneGeometry later without changing input semantics.
class NatsuDockSandbox final {
public:
	using ContentActivated = std::function<void(std::wstring_view)>;

	NatsuDockSandbox(
		GfxVM& virtualMachine,
		natsu::dock::DockLayoutSnapshot initialLayout,
		std::vector<natsu::dock::DockContentPolicy> policies,
		GfxVM::Rect siteBounds);
	~NatsuDockSandbox();

	NatsuDockSandbox(const NatsuDockSandbox&) = delete;
	NatsuDockSandbox& operator=(const NatsuDockSandbox&) = delete;

	void SetSiteBounds(GfxVM::Rect bounds);
	[[nodiscard]] GfxVM::Rect SiteBounds() const noexcept { return m_siteBounds; }
	void SetContentActivatedCallback(ContentActivated callback);

	[[nodiscard]] const natsu::dock::DockWorkspace& Workspace() const noexcept { return m_workspace; }
	[[nodiscard]] const natsu::dock::DockInteractionController& Interaction() const noexcept { return m_interaction; }
	[[nodiscard]] GfxVM::WindowId SiteWindow() const noexcept { return m_siteWindow; }
	[[nodiscard]] GfxVM::WindowId FloatingWindow(std::wstring_view floatingId) const noexcept;
	[[nodiscard]] GfxVM::WindowId PaneWindow(std::wstring_view paneId) const noexcept;
	[[nodiscard]] std::optional<GfxVM::Rect> TabBounds(std::wstring_view contentId) const noexcept;
	[[nodiscard]] const std::optional<natsu::dock::DockDropCandidate>& VisibleDropCandidate() const noexcept {
		return m_visibleDropCandidate;
	}
	[[nodiscard]] std::size_t DragPresentationCount() const noexcept { return m_dragPresentationCount; }
	[[nodiscard]] const std::vector<natsu::dock::DockInteractionActionKind>& ActionTrace() const noexcept {
		return m_actionTrace;
	}

private:
	struct TabView {
		natsu::dock::DockContentId contentId;
		GfxVM::Rect bounds;
	};

	struct PaneView {
		GfxVM::WindowId window = 0;
		natsu::dock::DockNodeId paneId;
		std::wstring hostId;
		std::vector<TabView> tabs;
	};

	static natsu::dock::DockPointDip ToDockPoint(GfxVM::Point point) noexcept;
	static natsu::dock::DockRectDip ToDockRect(GfxVM::Rect rect) noexcept;
	static GfxVM::Rect ToVmRect(const natsu::dock::DockRectDip& rect) noexcept;
	void SynchronizeView();
	void SynchronizeSite(
		const natsu::dock::DockNode* root,
		GfxVM::Rect bounds,
		GfxVM::WindowId parent,
		std::wstring_view hostId,
		std::set<natsu::dock::DockNodeId, std::less<>>& livePanes);
	void OnCommitted(const natsu::dock::DockCommandResult& result);
	void OnPointer(GfxVM::WindowId window, const GfxVM::PointerEvent& event);
	void OnKey(GfxVM::WindowId window, const GfxVM::KeyEvent& event);
	void BeginTabPress(PaneView& pane, const TabView& tab, const GfxVM::PointerEvent& event);
	natsu::dock::DockDropCandidate CandidateAt(GfxVM::Point screenPoint) const;
	std::size_t TabInsertionIndex(const PaneView& pane, GfxVM::Point screenPoint) const;
	void ApplyActions(const std::vector<natsu::dock::DockInteractionAction>& actions);
	PaneView* FindPaneByWindow(GfxVM::WindowId window) noexcept;
	const natsu::dock::DockNode* FindPaneNode(std::wstring_view paneId) const noexcept;

	GfxVM& m_vm;
	natsu::dock::DockWorkspace m_workspace;
	natsu::dock::DockController m_controller;
	natsu::dock::DockInteractionController m_interaction;
	natsu::dock::DockLayoutMetrics m_metrics;
	GfxVM::Rect m_siteBounds;
	GfxVM::WindowId m_siteWindow = 0;
	std::map<std::wstring, GfxVM::WindowId, std::less<>> m_floatingSites;
	std::map<natsu::dock::DockNodeId, PaneView, std::less<>> m_panes;
	ContentActivated m_contentActivated;
	natsu::dock::DockContentId m_notifiedActiveContent;
	std::vector<natsu::dock::DockInteractionActionKind> m_actionTrace;
	std::size_t m_dragPresentationCount = 0;
	std::optional<natsu::dock::DockDropCandidate> m_visibleDropCandidate;
	bool m_controlDown = false;
};

} // namespace gfx::dock
