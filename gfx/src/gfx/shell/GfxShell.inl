#include "precomp.hpp"

#include "GfxShell.hpp"

GFX_INLINE void gfx::shell::GfxShell::CreateDesktop() {
    gfx::ui::WidgetImpl* hTaskbar = m_pTaskbar.Create(nullptr);

    gfx::ui::EnvBase::SetWidgetPos(m_pTaskbar.GetHandle(), 100, 100);
    m_pTaskbar.SetWidgetSize(640, 24);
    m_pTaskbar.Show(true);
}
