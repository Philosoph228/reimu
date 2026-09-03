# gfx virtual GUI lab

`gfx` contains an in-process window system as well as a detached, deterministic
`GfxVM` used for behavior tests. The headless VM owns its windows, z-order,
focus, capture, coordinate transforms and input trace. It never creates a Win32
window.

The `gfx-dock-headless-tests` target compiles the real Natsu docking core from
`NATSU_SOURCE_ROOT` and connects it to `GfxVM` through `NatsuDockSandbox`.
Consequently model/controller/input behavior is shared with the HWND build; only
the platform adapter differs.

Configure and run from a Visual Studio developer shell:

```powershell
cmake -S . -B out/headless -G Ninja -DNATSU_SOURCE_ROOT=S:/dev/natsu
cmake --build out/headless --target gfx-dock-headless-tests
ctest --test-dir out/headless -R '^gfx-dock-headless$' --output-on-failure
```

The initial scenarios cover independent virtual desktops, pointer capture,
synchronous layout changes during tab activation, threshold-based document
tear-off, capture loss and Escape rollback. Rendering is intentionally separate:
future sandbox views can consume the same `DockLayoutGeometry` without changing
the input or persistence model.

## Interactive virtual desktop

`gfx-dock-sandbox-viewer` is the visible frontend over exactly the same `GfxVM`
and `NatsuDockSandbox`. It creates one real Win32 canvas only. Dock sites, panes,
floating trees, z-order, focus, capture and input routing remain virtual objects;
the canvas paints their deterministic snapshot using `DockLayoutGeometry`.

```powershell
cmake --build out/headless --target gfx-dock-sandbox-viewer
& .\out\headless\gfx-dock-sandbox-viewer.exe
```

Drag tabs to exercise the real Natsu interaction controller. `Ctrl` temporarily
disables docking, `Esc` cancels the current gesture and `F5` restores the sample
Visual Studio-like layout. The blue status strip exposes active content, virtual
capture, floating-tree count and trace size.

## Windows 2000-like desktop integration

`gfx-virtual-desktop` runs the existing gfx shell, taskbar, Explorer, Notepad and
Panit.ent implementation. `Natsu Dock Lab` is launched as a regular virtual
overlapped application and is also available from the virtual Start menu.

```powershell
cmake --build out/headless --target gfx-virtual-desktop
& .\out\headless\gfx-virtual-desktop.exe
```

This is the migration bridge, not the final OS boundary: `EnvBase` still owns
legacy static desktop state, while the dock application owns its isolated
`GfxVM`. The next architecture step is an instance-owned desktop environment
implementing the same virtual-window contract, so Natsu floating hosts can be
siblings of other desktop windows instead of being clipped to the application.

## One Win32 source, two window systems

Application code can keep ordinary Win32 declarations and calls. CMake compiles
the same translation unit twice:

- `gfx-win32-projection-native` sees the Windows SDK normally and links
  `user32.dll`;
- `gfx-win32-projection-virtual` force-includes `Win32Redirect.hpp` for that
  target only, so calls such as `CreateWindowExW`, `SetParent`, `SetWindowPos`,
  `SendMessageW`, focus and capture are projected to `gfx::win32emu`.

The redirect is deliberately a compile property of the virtual application
object target, not a global header replacement. The physical canvas/renderer
must live in a separate native translation unit without the forced include. This
keeps native User32 and virtual User32 symbols from colliding in a mixed host.

Virtual User32 state belongs to `VirtualWin32Context`; an RAII
`ScopedVirtualWin32Context` selects the receiving desktop per thread and restores
the previous one after nested execution. There is no process-wide desktop
singleton. The current compatibility slice covers class/window lifetime,
parenting and geometry, text/user data, synchronous and queued messages,
focus/capture/foreground state, invalidation and deterministic pointer/key
delivery through `GfxVM`.

```powershell
cmake --build out/headless --target gfx-win32-projection-native gfx-win32-projection-virtual
& .\out\headless\gfx-win32-projection-native.exe
& .\out\headless\gfx-win32-projection-virtual.exe
```

`Win32ProjectionApp.cpp` contains no gfx calls and is the shared conformance
program. This establishes the ABI boundary needed to move Natsu HWND adapters
incrementally; APIs outside the compatibility slice must be added to the
projection instead of silently falling through to the real desktop.

### Shared interactive Win32 demo

`Win32Demo.cpp` is a visible application example built from one source. It uses
ordinary `RegisterClassExW`, `CreateWindowExW`, `STATIC`, `BUTTON`, `WM_SIZE`,
capture and `WM_COMMAND` code:

```powershell
cmake --build out/headless --target gfx-win32-demo-native gfx-virtual-desktop
& .\out\headless\gfx-win32-demo-native.exe
& .\out\headless\gfx-virtual-desktop.exe
```

The first executable is a standalone Windows application linked to USER32. The
second embeds the virtual build inside the gfx desktop; it is also available as
`Shared Win32 Demo` in the virtual Start menu. Button clicks are dispatched by
`GfxVM` to the same window procedure and update the same counter `STATIC`.

`gfx-win32-demo-virtual-tests` performs that click without creating any native
window and verifies the resulting `WM_COMMAND`, text update and window cleanup.
