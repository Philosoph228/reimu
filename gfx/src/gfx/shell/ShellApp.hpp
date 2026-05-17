#pragma once

#include <gfx/App.hpp>

#include "GfxTaskbar.hpp"

namespace gfx::shell {

// ShellApp
class ShellApp : public gfx::GfxAppBase {
public:
    ShellApp();
    ~ShellApp() override = default;

private:
    GfxTaskbar m_pTaskbar;
};

} // namespace panitent

#include "./ShellApp.inl"
