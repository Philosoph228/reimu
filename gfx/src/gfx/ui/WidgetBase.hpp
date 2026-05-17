#pragma once

#include <cstdint>
#include <string>

namespace gfx {
namespace ui {

class WidgetImpl;

enum class WidgetMessage {
    Unknown = 0,
    Create,
    Destroy,
    Command,
    Size,
    NcCalc,
    NcPaint,
    Paint,
    NcMouseMove,
    NcMouseDown,
    NcMouseUp,
    MouseMove,
    MouseDown,
    MouseUp,
    DisplayChange,
    SetFocus,
    KillFocus,
    KeyDown,
    KeyUp,
    Char,
};

enum class InternalMouseEventType {
    Unknown = 0,
    Move,
    Down,
    Up
};

struct KeyEvent {
    uint32_t virtualKey = 0;
    bool shift = false;
    bool ctrl = false;
    bool alt = false;
    bool repeat = false;
};

struct CharEvent {
    uint32_t codepoint = 0;
    std::string utf8;
};

class WidgetStyle {
public:
    static constexpr unsigned int Border = 1;
    static constexpr unsigned int ClientEdge = 2;
    static constexpr unsigned int Overlapped = 4;
};

using WidgetProc = int (*)(WidgetImpl* hwnd, WidgetMessage message, void* wParam, void* lParam);

struct WidgetCreateStruct {
    int x;
    int y;
    int cx;
    int cy;
    WidgetImpl* hParent;
    unsigned int style;
    std::string text;
    WidgetProc widgetProc;
};

} // namespace ui
} // namespace gfx
