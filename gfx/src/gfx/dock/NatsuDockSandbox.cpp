#include <gfx/dock/NatsuDockSandbox.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>
#include <utility>

namespace gfx::dock {

namespace {

constexpr std::uint32_t kKeyControl = 0x11;
constexpr std::uint32_t kKeyEscape = 0x1B;

bool Contains(const GfxVM::Rect& rect, GfxVM::Point point) noexcept
{
	return rect.Contains(point);
}

} // namespace

NatsuDockSandbox::NatsuDockSandbox(
	GfxVM& virtualMachine,
	natsu::dock::DockLayoutSnapshot initialLayout,
	std::vector<natsu::dock::DockContentPolicy> policies,
	GfxVM::Rect siteBounds)
	: m_vm(virtualMachine),
	  m_workspace(std::move(initialLayout)),
	  m_controller(m_workspace),
	  m_interaction({ .dragThresholdX = 4.0, .dragThresholdY = 4.0 }),
	  m_siteBounds(siteBounds),
	  m_notifiedActiveContent(m_workspace.Layout().activeContent)
{
	for (natsu::dock::DockContentPolicy& policy : policies) {
		if (!m_workspace.RegisterPolicy(std::move(policy))) {
			throw std::invalid_argument("invalid or duplicate Natsu dock policy");
		}
	}
	if (!m_workspace.Validate()) throw std::invalid_argument("invalid Natsu dock layout");

	m_controller.SetCallbacks({
		[](std::wstring_view) { return true; },
		{},
		[this](const natsu::dock::DockCommandResult& result) { OnCommitted(result); }
	});
	m_siteWindow = m_vm.CreateVirtualWindow("natsu.dock.site", siteBounds);
	if (!m_siteWindow) throw std::runtime_error("could not create virtual dock site");
	SynchronizeView();
}

NatsuDockSandbox::~NatsuDockSandbox()
{
	if (m_siteWindow) (void)m_vm.DestroyWindow(m_siteWindow);
}

natsu::dock::DockPointDip NatsuDockSandbox::ToDockPoint(GfxVM::Point point) noexcept
{
	return { point.x, point.y };
}

natsu::dock::DockRectDip NatsuDockSandbox::ToDockRect(GfxVM::Rect rect) noexcept
{
	return { rect.x, rect.y, rect.width, rect.height };
}

GfxVM::Rect NatsuDockSandbox::ToVmRect(const natsu::dock::DockRectDip& rect) noexcept
{
	return { rect.x, rect.y, rect.width, rect.height };
}

void NatsuDockSandbox::SetSiteBounds(GfxVM::Rect bounds)
{
	if (bounds.width <= 0.0 || bounds.height <= 0.0) return;
	m_siteBounds = bounds;
	(void)m_vm.SetWindowRect(m_siteWindow, bounds);
	SynchronizeView();
}

void NatsuDockSandbox::SetContentActivatedCallback(ContentActivated callback)
{
	m_contentActivated = std::move(callback);
}

GfxVM::WindowId NatsuDockSandbox::PaneWindow(std::wstring_view paneId) const noexcept
{
	const auto found = m_panes.find(paneId);
	return found == m_panes.end() ? 0 : found->second.window;
}

GfxVM::WindowId NatsuDockSandbox::FloatingWindow(std::wstring_view floatingId) const noexcept
{
	const auto found = m_floatingSites.find(floatingId);
	return found == m_floatingSites.end() ? 0 : found->second;
}

std::optional<GfxVM::Rect> NatsuDockSandbox::TabBounds(std::wstring_view contentId) const noexcept
{
	for (const auto& [paneId, pane] : m_panes) {
		const auto found = std::find_if(pane.tabs.begin(), pane.tabs.end(), [&](const TabView& tab) {
			return tab.contentId == contentId;
		});
		if (found != pane.tabs.end()) return found->bounds;
	}
	return std::nullopt;
}

const natsu::dock::DockNode* NatsuDockSandbox::FindPaneNode(std::wstring_view paneId) const noexcept
{
	const natsu::dock::DockNode* node = natsu::dock::DockLayoutModel::FindNode(
		m_workspace.Layout(), paneId);
	return node && node->kind == natsu::dock::DockNodeKind::Pane ? node : nullptr;
}

void NatsuDockSandbox::SynchronizeSite(
	const natsu::dock::DockNode* root,
	GfxVM::Rect bounds,
	GfxVM::WindowId parent,
	std::wstring_view hostId,
	std::set<natsu::dock::DockNodeId, std::less<>>& livePanes)
{
	const natsu::dock::DockLayoutGeometry geometry = natsu::dock::DockLayoutEngine::Compute(
		root, ToDockRect(bounds), m_metrics);
	for (const auto& [paneId, paneGeometry] : geometry.panes) {
		const natsu::dock::DockNode* paneNode = FindPaneNode(paneId);
		if (!paneNode) continue;
		livePanes.insert(paneId);
		auto found = m_panes.find(paneId);
		if (found != m_panes.end() && found->second.hostId != hostId) {
			(void)m_vm.DestroyWindow(found->second.window);
			m_panes.erase(found);
			found = m_panes.end();
		}
		if (found == m_panes.end()) {
			PaneView pane;
			pane.paneId = paneId;
			pane.hostId = hostId;
			pane.window = m_vm.CreateVirtualWindow(
				"natsu.dock.pane",
				ToVmRect(paneGeometry.bounds),
				parent,
				[this](GfxVM&, GfxVM::WindowId window, const GfxVM::PointerEvent& event) {
					OnPointer(window, event);
				},
				[this](GfxVM&, GfxVM::WindowId window, const GfxVM::KeyEvent& event) {
					OnKey(window, event);
				});
			found = m_panes.emplace(paneId, std::move(pane)).first;
		}
		else {
			(void)m_vm.SetWindowRect(found->second.window, ToVmRect(paneGeometry.bounds));
		}

		found->second.tabs.clear();
		const natsu::dock::DockTabStripGeometry tabs = natsu::dock::DockLayoutEngine::ComputeTabs(
			*paneNode,
			paneGeometry.tabStripBounds,
			m_metrics,
			[](std::wstring_view text) { return 7.0 * static_cast<double>(text.size()); });
		for (const natsu::dock::DockTabGeometry& tab : tabs.visibleTabs) {
			found->second.tabs.push_back({ tab.contentId, ToVmRect(tab.bounds) });
		}
	}
}

void NatsuDockSandbox::SynchronizeView()
{
	std::set<natsu::dock::DockNodeId, std::less<>> livePanes;
	std::set<std::wstring, std::less<>> liveFloatingSites;
	SynchronizeSite(
		m_workspace.Layout().root.get(), m_siteBounds, m_siteWindow, L"", livePanes);

	for (const natsu::dock::DockFloatingWindowState& floating : m_workspace.Layout().floatingWindows) {
		liveFloatingSites.insert(floating.id);
		auto found = m_floatingSites.find(floating.id);
		if (found == m_floatingSites.end()) {
			const GfxVM::WindowId window = m_vm.CreateVirtualWindow(
				"natsu.dock.floating", ToVmRect(floating.bounds));
			found = m_floatingSites.emplace(floating.id, window).first;
		}
		else {
			(void)m_vm.SetWindowRect(found->second, ToVmRect(floating.bounds));
			(void)m_vm.BringToFront(found->second);
		}
		SynchronizeSite(
			floating.root.get(), ToVmRect(floating.bounds), found->second, floating.id, livePanes);
	}

	for (auto iterator = m_panes.begin(); iterator != m_panes.end();) {
		if (livePanes.contains(iterator->first)) {
			++iterator;
			continue;
		}
		(void)m_vm.DestroyWindow(iterator->second.window);
		iterator = m_panes.erase(iterator);
	}
	for (auto iterator = m_floatingSites.begin(); iterator != m_floatingSites.end();) {
		if (liveFloatingSites.contains(iterator->first)) {
			++iterator;
			continue;
		}
		(void)m_vm.DestroyWindow(iterator->second);
		iterator = m_floatingSites.erase(iterator);
	}
}

void NatsuDockSandbox::OnCommitted(const natsu::dock::DockCommandResult& result)
{
	if (result.Changed()) SynchronizeView();
	const natsu::dock::DockContentId active = m_workspace.Layout().activeContent;
	if (active == m_notifiedActiveContent) return;
	m_notifiedActiveContent = active;
	const ContentActivated callback = m_contentActivated;
	if (callback) callback(active);
}

NatsuDockSandbox::PaneView* NatsuDockSandbox::FindPaneByWindow(GfxVM::WindowId window) noexcept
{
	const auto found = std::find_if(m_panes.begin(), m_panes.end(), [window](const auto& entry) {
		return entry.second.window == window;
	});
	return found == m_panes.end() ? nullptr : &found->second;
}

void NatsuDockSandbox::BeginTabPress(
	PaneView& pane,
	const TabView& tab,
	const GfxVM::PointerEvent& event)
{
	const natsu::dock::DockNode* sourcePane = FindPaneNode(pane.paneId);
	const natsu::dock::DockContentPolicy* policy = m_workspace.Policy(tab.contentId);
	if (!sourcePane || !policy) return;
	const natsu::dock::DockPaneKind paneKind = sourcePane->paneKind;
	const natsu::dock::DockCapabilities capabilities = policy->capabilities;
	const natsu::dock::DockContentKind naturalKind = policy->kind;
	const natsu::dock::DockNodeId paneId = pane.paneId;
	const GfxVM::WindowId paneWindow = pane.window;
	const natsu::dock::DockContentId contentId = tab.contentId;

	// Screen coordinates are captured before Activate. The activation callback is
	// intentionally allowed to synchronously change site/pane geometry, exactly
	// like contextual command bars do in the Win32 AppFrame.
	const natsu::dock::DockPointDip physicalPress = ToDockPoint(event.screen);
	natsu::dock::DockCommand activate;
	activate.kind = natsu::dock::DockCommandKind::Activate;
	activate.contents = { contentId };
	activate.sourcePaneId = paneId;
	if (!m_controller.Execute(activate).Succeeded()) return;

	const std::optional<GfxVM::Rect> currentBounds = m_vm.GetWindowRect(paneWindow);
	if (!currentBounds) return;
	ApplyActions(m_interaction.BeginPress(
		{ contentId },
		paneId,
		paneKind,
		ToDockRect(*currentBounds),
		physicalPress,
		capabilities,
		natsu::dock::DockPayloadKind::Contents,
		naturalKind));
}

std::size_t NatsuDockSandbox::TabInsertionIndex(
	const PaneView& pane,
	GfxVM::Point screenPoint) const
{
	for (std::size_t index = 0; index < pane.tabs.size(); ++index) {
		const GfxVM::Rect& bounds = pane.tabs[index].bounds;
		if (screenPoint.x < bounds.x + bounds.width / 2.0) return index;
		if (bounds.Contains(screenPoint)) return index + 1;
	}
	return pane.tabs.size();
}

natsu::dock::DockDropCandidate NatsuDockSandbox::CandidateAt(GfxVM::Point screenPoint) const
{
	const GfxVM::WindowId hitWindow = m_vm.HitTest(screenPoint);
	for (const auto& [paneId, pane] : m_panes) {
		// Resolve overlap through the VM z-order. Iterating pane IDs directly can
		// otherwise target a main-site pane hidden below a virtual floating host.
		if (pane.window != hitWindow) continue;
		const std::optional<GfxVM::Rect> bounds = m_vm.GetWindowRect(pane.window);
		if (!bounds || !Contains(*bounds, screenPoint)) continue;
		const natsu::dock::DockNode* paneNode = FindPaneNode(paneId);
		if (!paneNode) continue;
		natsu::dock::DockDropCandidate candidate;
		candidate.valid = true;
		candidate.target = natsu::dock::DockInsertTarget(
			natsu::dock::DockTargetScope::Pane,
			natsu::dock::DockDropZone::Center,
			paneId,
			TabInsertionIndex(pane, screenPoint));
		candidate.targetPaneKind = paneNode->paneKind;
		candidate.destinationPaneKind = paneNode->paneKind;
		candidate.previewBounds = ToDockRect(*bounds);
		return candidate;
	}
	return {};
}

void NatsuDockSandbox::ApplyActions(
	const std::vector<natsu::dock::DockInteractionAction>& actions)
{
	for (const natsu::dock::DockInteractionAction& action : actions) {
		m_actionTrace.push_back(action.kind);
		switch (action.kind) {
		case natsu::dock::DockInteractionActionKind::CapturePointer:
			if (PaneView* pane = FindPaneByWindow(m_vm.FocusWindow())) {
				(void)m_vm.SetCapture(pane->window);
			}
			break;
		case natsu::dock::DockInteractionActionKind::ReleasePointer:
			m_vm.ReleaseCapture();
			break;
		case natsu::dock::DockInteractionActionKind::BeginDragPresentation:
			++m_dragPresentationCount;
			break;
		case natsu::dock::DockInteractionActionKind::ShowGuides:
			m_visibleDropCandidate = action.candidate.valid
				? std::optional<natsu::dock::DockDropCandidate>(action.candidate)
				: std::nullopt;
			break;
		case natsu::dock::DockInteractionActionKind::HideGuides:
			m_visibleDropCandidate.reset();
			break;
		case natsu::dock::DockInteractionActionKind::ExecuteCommand:
			(void)m_controller.Execute(action.command);
			break;
		default:
			break;
		}
	}
}

void NatsuDockSandbox::OnPointer(
	GfxVM::WindowId window,
	const GfxVM::PointerEvent& event)
{
	PaneView* pane = FindPaneByWindow(window);
	if (!pane) return;
	switch (event.type) {
	case GfxVM::PointerEventType::Down: {
		const auto tab = std::find_if(pane->tabs.begin(), pane->tabs.end(), [&](const TabView& value) {
			return value.bounds.Contains(event.screen);
		});
		if (tab != pane->tabs.end()) BeginTabPress(*pane, *tab, event);
		break;
	}
	case GfxVM::PointerEventType::Move:
		if (m_interaction.IsActive()) {
			const natsu::dock::DockDropCandidate candidate = CandidateAt(event.screen);
			ApplyActions(m_interaction.SetControlDown(m_controlDown, candidate));
			ApplyActions(m_interaction.PointerMove(ToDockPoint(event.screen), candidate));
		}
		break;
	case GfxVM::PointerEventType::Up:
		if (m_interaction.IsActive()) {
			const natsu::dock::DockDropCandidate candidate = CandidateAt(event.screen);
			ApplyActions(m_interaction.SetControlDown(m_controlDown, candidate));
			ApplyActions(m_interaction.PointerMove(ToDockPoint(event.screen), candidate));
			ApplyActions(m_interaction.PointerUp(ToDockPoint(event.screen), candidate));
		}
		break;
	case GfxVM::PointerEventType::Cancel:
		if (m_interaction.IsActive()) ApplyActions(m_interaction.CaptureLost());
		break;
	}
}

void NatsuDockSandbox::OnKey(
	GfxVM::WindowId,
	const GfxVM::KeyEvent& event)
{
	if (event.key == kKeyControl) {
		m_controlDown = event.type == GfxVM::KeyEventType::Down;
		if (m_interaction.IsActive()) {
			ApplyActions(m_interaction.SetControlDown(
				m_controlDown, CandidateAt(m_vm.PointerPosition())));
		}
		return;
	}
	if (event.type == GfxVM::KeyEventType::Down && event.key == kKeyEscape && m_interaction.IsActive()) {
		ApplyActions(m_interaction.Escape());
	}
}

} // namespace gfx::dock
