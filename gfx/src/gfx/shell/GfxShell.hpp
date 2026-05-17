#pragma once

#include <gfx/shell/GfxTaskbar.hpp>

namespace gfx::shell {

class GfxShell {
public:
    GfxShell() = default;
    virtual ~GfxShell() = default;

    void CreateDesktop();

private:
    GfxTaskbar m_pTaskbar;
};

} // namespace gfx::shell

#include "./GfxShell.inl"
