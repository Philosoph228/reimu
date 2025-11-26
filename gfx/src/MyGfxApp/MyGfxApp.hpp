#pragma once

#include "AppFrame.hpp"
#include <gfx/App.hpp>

// MyGfxApp
class MyGfxApp : public GfxAppBase {
public:
    MyGfxApp();
    virtual ~MyGfxApp() = default;

private:
    AppFrame m_pAppFrame;
};

#include "./MyGfxApp.inl"
