#pragma once

#include <common/DockWorkspace.hpp>

#include <vector>

namespace gfx::dock {

// Shared deterministic desktop fixture used by both the headless runner and
// visible virtual-OS applications. Keeping it outside either frontend prevents
// the visual lab from growing a second docking model.
natsu::dock::DockLayoutSnapshot MakeVisualStudioScenario();
std::vector<natsu::dock::DockContentPolicy> MakeVisualStudioScenarioPolicies();

} // namespace gfx::dock
