#pragma once

#include "AppFrame.hpp"
#include <gfx/App.hpp>

namespace panitent {

// PanitentApp
class PanitentApp : public gfx::GfxAppBase {
public:
    PanitentApp();
    ~PanitentApp() override = default;

private:
    AppFrame m_pAppFrame;
};

} // namespace panitent

#include "./PanitentApp.inl"
