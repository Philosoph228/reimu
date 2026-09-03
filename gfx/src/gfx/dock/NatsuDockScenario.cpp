#include <gfx/dock/NatsuDockScenario.hpp>

#include <common/DockModel.hpp>

#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace gfx::dock {

namespace {

using namespace natsu::dock;

std::unique_ptr<DockNode> Split(
	DockNodeId id,
	DockOrientation orientation,
	std::unique_ptr<DockNode> first,
	std::unique_ptr<DockNode> second,
	double firstWeight,
	double secondWeight,
	double firstFixed = 0.0,
	double secondFixed = 0.0)
{
	std::vector<std::unique_ptr<DockNode>> children;
	children.push_back(std::move(first));
	children.push_back(std::move(second));
	return DockLayoutModel::MakeSplit(
		std::move(id), orientation, std::move(children),
		{ firstWeight, secondWeight }, { firstFixed, secondFixed });
}

} // namespace

natsu::dock::DockLayoutSnapshot MakeVisualStudioScenario()
{
	DockLayoutSnapshot layout;
	const DockNodeId documentWell = layout.mainSite.documentWellPaneId;

	auto documents = DockLayoutModel::MakePane(
		documentWell,
		DockPaneMode::DocumentWell,
		DockTabPlacement::Top,
		{ L"Start Page", L"DockModel.cpp", L"Mail workflow" });
	documents->activeContent = L"DockModel.cpp";

	auto left = DockLayoutModel::MakePane(
		L"left-tools", DockPaneMode::Tool, DockTabPlacement::Bottom,
		{ L"Solution Explorer", L"Class View" });
	left->activeContent = L"Solution Explorer";
	left->dockSide = DockSide::Left;

	auto right = DockLayoutModel::MakePane(
		L"right-tools", DockPaneMode::Tool, DockTabPlacement::Bottom,
		{ L"Properties", L"Diagnostics" });
	right->activeContent = L"Properties";
	right->dockSide = DockSide::Right;

	auto bottom = DockLayoutModel::MakePane(
		L"bottom-tools", DockPaneMode::Tool, DockTabPlacement::Bottom,
		{ L"Output", L"Error List" });
	bottom->activeContent = L"Output";
	bottom->dockSide = DockSide::Bottom;

	auto center = Split(
		L"center-split", DockOrientation::Vertical,
		std::move(documents), std::move(bottom), 0.76, 0.24, 0.0, 170.0);
	auto centerAndRight = Split(
		L"right-split", DockOrientation::Horizontal,
		std::move(center), std::move(right), 0.78, 0.22, 0.0, 220.0);
	layout.root = Split(
		L"root-split", DockOrientation::Horizontal,
		std::move(left), std::move(centerAndRight), 0.18, 0.82, 220.0, 0.0);
	layout.mainSite.activePaneId = documentWell;
	layout.activeContent = L"DockModel.cpp";
	layout.mruContents = { L"DockModel.cpp", L"Mail workflow", L"Start Page" };
	layout.knownContentIds = {
		L"Start Page", L"DockModel.cpp", L"Mail workflow",
		L"Solution Explorer", L"Class View", L"Properties",
		L"Diagnostics", L"Output", L"Error List"
	};
	DockLayoutModel::Normalize(layout);
	return layout;
}

std::vector<natsu::dock::DockContentPolicy> MakeVisualStudioScenarioPolicies()
{
	std::vector<DockContentPolicy> result;
	for (std::wstring_view id : { L"Start Page", L"DockModel.cpp", L"Mail workflow" }) {
		DockContentPolicy policy;
		policy.id = id;
		policy.kind = DockContentKind::Document;
		policy.capabilities = DefaultDocumentCapabilities;
		result.push_back(std::move(policy));
	}
	for (std::wstring_view id : {
		L"Solution Explorer", L"Class View", L"Properties",
		L"Diagnostics", L"Output", L"Error List" }) {
		DockContentPolicy policy;
		policy.id = id;
		policy.kind = DockContentKind::Tool;
		policy.capabilities = DefaultToolCapabilities;
		result.push_back(std::move(policy));
	}
	return result;
}

} // namespace gfx::dock
