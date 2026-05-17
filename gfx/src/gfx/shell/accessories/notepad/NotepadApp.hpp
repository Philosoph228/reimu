#pragma once

#include <gfx/App.hpp>

#include "AppFrame.hpp"

namespace gfx::shell::accessories::notepad {

// NotepadApp
class NotepadApp : public gfx::GfxAppBase {
public:
    NotepadApp();
    ~NotepadApp() override = default;

private:
    AppFrame m_pAppFrame;
};

} // namespace gfx::shell::accessories::notepad

#include "./NotepadApp.inl"
