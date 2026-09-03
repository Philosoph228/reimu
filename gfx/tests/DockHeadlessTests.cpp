#include <gfx/GfxVM.hpp>
#include <gfx/dock/NatsuDockSandbox.hpp>

#include <common/DockModel.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {

using namespace natsu::dock;

void Require(bool condition, std::string_view message)
{
	if (!condition) throw std::runtime_error(std::string(message));
}

DockLayoutSnapshot TwoDocumentLayout()
{
	DockLayoutSnapshot layout;
	layout.root->contents = { L"document-a", L"document-b" };
	layout.root->activeContent = L"document-a";
	layout.mainSite.activePaneId = layout.root->id;
	layout.activeContent = L"document-a";
	layout.mruContents = { L"document-a", L"document-b" };
	layout.knownContentIds = { L"document-a", L"document-b" };
	return layout;
}

std::vector<DockContentPolicy> TwoDocumentPolicies()
{
	DockContentPolicy first;
	first.id = L"document-a";
	first.kind = DockContentKind::Document;
	first.capabilities = DefaultDocumentCapabilities;
	DockContentPolicy second = first;
	second.id = L"document-b";
	return { std::move(first), std::move(second) };
}

gfx::GfxVM::Point InsideTab(const gfx::GfxVM::Rect& bounds)
{
	return {
		bounds.x + std::min(16.0, std::max(1.0, bounds.width / 4.0)),
		bounds.y + bounds.height / 2.0
	};
}

struct Fixture {
	gfx::GfxVM vm;
	gfx::dock::NatsuDockSandbox sandbox;

	Fixture()
		: sandbox(vm, TwoDocumentLayout(), TwoDocumentPolicies(), { 40.0, 30.0, 1200.0, 760.0 })
	{
	}
};

void TestVirtualMachinesAreIsolated()
{
	gfx::GfxVM first;
	gfx::GfxVM second;
	int firstMoves = 0;
	int secondMoves = 0;
	const auto firstWindow = first.CreateVirtualWindow("first", { 0.0, 0.0, 100.0, 100.0 }, 0,
		[&](gfx::GfxVM&, gfx::GfxVM::WindowId, const gfx::GfxVM::PointerEvent& event) {
			if (event.type == gfx::GfxVM::PointerEventType::Move) ++firstMoves;
		});
	const auto secondWindow = second.CreateVirtualWindow("second", { 0.0, 0.0, 100.0, 100.0 }, 0,
		[&](gfx::GfxVM&, gfx::GfxVM::WindowId, const gfx::GfxVM::PointerEvent& event) {
			if (event.type == gfx::GfxVM::PointerEventType::Move) ++secondMoves;
		});
	Require(firstWindow == 1 && secondWindow == 1, "VM-local handles are not deterministic");
	Require(first.SetCapture(firstWindow), "first VM could not capture its virtual pointer");
	Require(first.SendPointer(gfx::GfxVM::PointerEventType::Move, { 500.0, 500.0 }),
		"captured virtual pointer was not delivered outside the window");
	Require(firstMoves == 1 && secondMoves == 0 && second.CaptureWindow() == 0,
		"two virtual desktops leaked input or capture state");
}

void TestStationaryPointerSurvivesSynchronousRelayout()
{
	Fixture fixture;
	const auto tab = fixture.sandbox.TabBounds(L"document-b");
	Require(tab.has_value(), "Document B tab is not visible in the virtual document well");
	const gfx::GfxVM::Point physicalPointer = InsideTab(*tab);
	const auto paneId = fixture.sandbox.Workspace().Layout().root->id;
	const auto paneWindow = fixture.sandbox.PaneWindow(paneId);
	const auto oldPaneBounds = fixture.vm.GetWindowRect(paneWindow);
	Require(oldPaneBounds.has_value(), "virtual document pane is missing");

	fixture.sandbox.SetContentActivatedCallback([&](std::wstring_view contentId) {
		if (contentId == L"document-b") {
			// Equivalent to AppFrame synchronously inserting a contextual command-bar
			// row while DockManager is still handling the tab mouse-down.
			fixture.sandbox.SetSiteBounds({ 40.0, 62.0, 1200.0, 728.0 });
		}
	});

	Require(fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Down, physicalPointer),
		"virtual tab pointer-down was not dispatched");
	Require(fixture.sandbox.Workspace().Layout().activeContent == L"document-b",
		"virtual tab pointer-down did not activate Document B");
	const auto newPaneBounds = fixture.vm.GetWindowRect(paneWindow);
	Require(newPaneBounds && std::abs(newPaneBounds->y - oldPaneBounds->y - 32.0) < 0.001,
		"activation callback did not synchronously relayout the virtual pane");
	Require(fixture.vm.CaptureWindow() == paneWindow, "tab press did not capture the virtual pointer");

	Require(fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Move, physicalPointer),
		"stationary captured pointer move was not dispatched");
	Require(fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Up, physicalPointer),
		"stationary captured pointer-up was not dispatched");
	Require(!fixture.sandbox.Interaction().IsActive() && fixture.vm.CaptureWindow() == 0,
		"stationary click left a live drag/capture transaction");
	Require(fixture.sandbox.DragPresentationCount() == 0,
		"stationary screen pointer crossed the drag threshold after relayout");
	Require(fixture.sandbox.Workspace().Layout().floatingWindows.empty(),
		"stationary document click incorrectly detached into a floating tree");

	std::vector<gfx::GfxVM::PointerEvent> paneEvents;
	for (const gfx::GfxVM::TraceEvent& event : fixture.vm.Trace()) {
		if (event.kind == gfx::GfxVM::TraceEvent::Kind::Pointer && event.window == paneWindow) {
			paneEvents.push_back(event.pointer);
		}
	}
	Require(paneEvents.size() >= 3 &&
		paneEvents[0].screen.y == paneEvents[1].screen.y &&
		std::abs(paneEvents[0].client.y - paneEvents[1].client.y - 32.0) < 0.001,
		"virtual desktop did not expose changed client coordinates for one physical pointer");
}

void TestDragOutsideCreatesFloatingDocument()
{
	Fixture fixture;
	const auto tab = fixture.sandbox.TabBounds(L"document-b");
	Require(tab.has_value(), "Document B tab is unavailable for virtual tear-off");
	const gfx::GfxVM::Point press = InsideTab(*tab);
	Require(fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Down, press),
		"virtual tear-off pointer-down failed");
	Require(fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Move, { 1500.0, 950.0 }),
		"virtual tear-off pointer-move failed");
	Require(fixture.sandbox.DragPresentationCount() == 1,
		"real Natsu input controller did not request drag presentation after threshold");
	Require(fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Up, { 1500.0, 950.0 }),
		"virtual tear-off pointer-up failed");
	Require(fixture.sandbox.Workspace().Layout().floatingWindows.size() == 1,
		"drop outside the virtual dock site did not create a floating document");
	const DockNode* floatingPane = DockLayoutModel::FindPaneContaining(
		fixture.sandbox.Workspace().Layout(), L"document-b");
	Require(floatingPane && floatingPane->paneKind == DockPaneMode::DocumentWell,
		"virtual tear-off lost the document-well presentation mode");
}

void TestCaptureLossAndEscapeCancelAtomically()
{
	{
		Fixture fixture;
		const auto tab = fixture.sandbox.TabBounds(L"document-b");
		Require(tab.has_value(), "capture-loss fixture has no Document B tab");
		const gfx::GfxVM::Point press = InsideTab(*tab);
		(void)fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Down, press);
		(void)fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Move, { press.x + 20.0, press.y });
		fixture.vm.LoseCapture();
		Require(!fixture.sandbox.Interaction().IsActive() && fixture.vm.CaptureWindow() == 0,
			"virtual capture loss did not cancel the dock transaction");
		Require(fixture.sandbox.Workspace().Layout().floatingWindows.empty(),
			"capture-loss cancellation mutated persistent layout");
	}

	{
		Fixture fixture;
		const auto tab = fixture.sandbox.TabBounds(L"document-b");
		Require(tab.has_value(), "escape fixture has no Document B tab");
		const gfx::GfxVM::Point press = InsideTab(*tab);
		(void)fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Down, press);
		(void)fixture.vm.SendPointer(gfx::GfxVM::PointerEventType::Move, { 1500.0, 950.0 });
		Require(fixture.sandbox.Interaction().IsActive(), "escape fixture never entered drag state");
		(void)fixture.vm.SendKey({ gfx::GfxVM::KeyEventType::Down, 0x1B });
		Require(!fixture.sandbox.Interaction().IsActive() && fixture.vm.CaptureWindow() == 0,
			"Escape did not cancel the virtual dock transaction");
		Require(fixture.sandbox.Workspace().Layout().floatingWindows.empty(),
			"Escape cancellation committed a floating layout");
	}
}

} // namespace

int main()
{
	try {
		TestVirtualMachinesAreIsolated();
		TestStationaryPointerSurvivesSynchronousRelayout();
		TestDragOutsideCreatesFloatingDocument();
		TestCaptureLossAndEscapeCancelAtomically();
		std::cout << "gfx Natsu headless dock tests: PASS (4 scenarios)\n";
		return 0;
	}
	catch (const std::exception& error) {
		std::cerr << "gfx Natsu headless dock tests: FAIL: " << error.what() << '\n';
		return 1;
	}
}
