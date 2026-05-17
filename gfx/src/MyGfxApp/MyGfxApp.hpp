#pragma once

#include "AppFrame.hpp"
#include <gfx/App.hpp>

// MyGfxApp
class MyGfxApp : public gfx::GfxAppBase {
public:
    MyGfxApp();
    ~MyGfxApp() override = default;

private:
    AppFrame m_pAppFrame;
};

#include "./MyGfxApp.inl"
