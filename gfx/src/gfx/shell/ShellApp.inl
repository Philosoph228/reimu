#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp>

GFX_INLINE gfx::shell::ShellApp::ShellApp() {
    using namespace gfx::ui;

    gfx::ui::WidgetImpl* hTaskbar = m_pTaskbar.Create(nullptr);

    gfx::ui::EnvBase::SetWidgetPos(m_pTaskbar.GetHandle(), 100, 100);
    m_pTaskbar.SetWidgetSize(640, 24);
    m_pTaskbar.Show(true);
}
