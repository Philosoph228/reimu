#pragma once

#include <cstdint>
#include <string>

#include <gfx/math/Math.hpp>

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
    NcHitTest,
    NcPaint,
    Paint,
    NcMouseMove,
    NcMouseDown,
    NcMouseUp,
    NcMouseDoubleClick,
    MouseMove,
    MouseDown,
    MouseUp,
    MouseDoubleClick,
    DisplayChange,
    SetFocus,
    KillFocus,
    KeyDown,
    KeyUp,
    Char,
    Close,
    GetMinMaxInfo,
    WindowStateChanged,
};

enum class InternalMouseEventType {
    Unknown = 0,
    Move,
    Down,
    Up,
    DoubleClick,
};

enum class MouseCaptureMode {
    Client = 0,
    NonClient,
};

enum class NcHitTest : int {
    Nowhere = 0,
    Client,
    Caption,
    SysMenu,
    Menu,
    MinButton,
    MaxButton,
    Close,
    Left,
    Right,
    Top,
    Bottom,
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
    Border,
};

struct NcMouseEvent {
    int xWidget = 0;
    int yWidget = 0;
    int xScreen = 0;
    int yScreen = 0;
    NcHitTest hitTest = NcHitTest::Nowhere;
};

enum class MouseCursor {
    Arrow = 0,
    SizeWE,
    SizeNS,
    SizeNWSE,
    SizeNESW,
};

enum class WidgetWindowState {
    Normal = 0,
    Minimized,
    Maximized,
};

struct MinMaxInfo {
    int minTrackWidth = 160;
    int minTrackHeight = 96;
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
    static constexpr unsigned int Resizable = 8;
    static constexpr unsigned int SysMenu = 16;
    static constexpr unsigned int MinimizeBox = 32;
    static constexpr unsigned int MaximizeBox = 64;
    static constexpr unsigned int CloseBox = 128;
    static constexpr unsigned int TopMost = 256;
    static constexpr unsigned int OverlappedWindow =
        Overlapped | Resizable | SysMenu | MinimizeBox | MaximizeBox | CloseBox;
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
