#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp>

GFX_INLINE gfx::shell::accessories::notepad::NotepadApp::NotepadApp() {
    using namespace gfx::ui;

    WidgetImpl* hAppFrame = m_pAppFrame.Create(nullptr);

    EnvBase::SetWidgetPos(m_pAppFrame.GetHandle(), 100, 100);
    m_pAppFrame.SetWidgetSize(640, 480);
    m_pAppFrame.Show(true);
}
