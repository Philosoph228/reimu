cmake_minimum_required(VERSION 3.25)

project(gfx-headless-lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(NATSU_SOURCE_ROOT "S:/dev/natsu" CACHE PATH
  "Path to the Natsu checkout whose real docking core is exercised headlessly.")
if(NOT EXISTS "${NATSU_SOURCE_ROOT}/include/common/DockInteraction.hpp")
  message(FATAL_ERROR "NATSU_SOURCE_ROOT does not contain the Natsu docking core: ${NATSU_SOURCE_ROOT}")
endif()

# Compile the same implementation units used by the HWND DockManager.  This is
# intentionally not a mock/reimplementation of docking behavior; only the
# window-system adapter is virtual.
add_library(gfx-natsu-dock-core STATIC
  "${NATSU_SOURCE_ROOT}/src/common/DockController.cpp"
  "${NATSU_SOURCE_ROOT}/src/common/DockInteraction.cpp"
  "${NATSU_SOURCE_ROOT}/src/common/DockJson.cpp"
  "${NATSU_SOURCE_ROOT}/src/common/DockLayoutEngine.cpp"
  "${NATSU_SOURCE_ROOT}/src/common/DockModel.cpp"
  "${NATSU_SOURCE_ROOT}/src/common/DockWorkspace.cpp")
target_include_directories(gfx-natsu-dock-core
  PUBLIC "${NATSU_SOURCE_ROOT}/include"
  PRIVATE "${NATSU_SOURCE_ROOT}/src")
target_compile_definitions(gfx-natsu-dock-core PRIVATE
  WINVER=0x0A00 _WIN32_WINNT=0x0A00 UNICODE _UNICODE NOMINMAX
  _CRT_SECURE_NO_WARNINGS)

add_library(gfx-vm INTERFACE)
target_sources(gfx-vm INTERFACE
  gfx/src/gfx/GfxVM.hpp
  gfx/src/gfx/GfxVM.inl)
target_include_directories(gfx-vm INTERFACE gfx/src)

add_library(gfx-headless-vm STATIC
  gfx/src/gfx/dock/NatsuDockSandbox.hpp
  gfx/src/gfx/dock/NatsuDockSandbox.cpp
  gfx/src/gfx/dock/NatsuDockScenario.hpp
  gfx/src/gfx/dock/NatsuDockScenario.cpp)
target_include_directories(gfx-headless-vm PUBLIC gfx/src)
target_link_libraries(gfx-headless-vm PUBLIC gfx-vm gfx-natsu-dock-core)

add_library(gfx-win32emu STATIC
  gfx/src/gfx/win32emu/VirtualUser32.hpp
  gfx/src/gfx/win32emu/Win32Redirect.hpp
  gfx/src/gfx/win32emu/VirtualUser32.cpp)
target_include_directories(gfx-win32emu PUBLIC gfx/src)
target_link_libraries(gfx-win32emu PUBLIC gfx-vm)

add_library(gfx-win32-projection-app-native OBJECT
  gfx/tests/Win32ProjectionApp.cpp)
add_library(gfx-win32-projection-app-virtual OBJECT
  gfx/tests/Win32ProjectionApp.cpp)
target_include_directories(gfx-win32-projection-app-virtual PRIVATE gfx/src)
target_compile_definitions(gfx-win32-projection-app-virtual PRIVATE
  GFX_TARGET_VIRTUAL_WIN32=1)
if(MSVC)
  target_compile_options(gfx-win32-projection-app-virtual PRIVATE
    /FI${CMAKE_CURRENT_SOURCE_DIR}/gfx/src/gfx/win32emu/Win32Redirect.hpp)
endif()

add_executable(gfx-win32-projection-native
  gfx/tests/Win32ProjectionNativeMain.cpp
  $<TARGET_OBJECTS:gfx-win32-projection-app-native>)
target_link_libraries(gfx-win32-projection-native PRIVATE user32)

add_executable(gfx-win32-projection-virtual
  gfx/tests/Win32ProjectionVirtualMain.cpp
  $<TARGET_OBJECTS:gfx-win32-projection-app-virtual>)
target_link_libraries(gfx-win32-projection-virtual PRIVATE gfx-win32emu)

# A real Win32 sample compiled from one implementation source for both hosts.
add_library(gfx-win32-demo-source-native OBJECT
  gfx/src/samples/win32_demo/Win32Demo.hpp
  gfx/src/samples/win32_demo/Win32Demo.cpp)
add_library(gfx-win32-demo-source-virtual OBJECT
  gfx/src/samples/win32_demo/Win32Demo.hpp
  gfx/src/samples/win32_demo/Win32Demo.cpp)
target_include_directories(gfx-win32-demo-source-native PRIVATE gfx/src)
target_include_directories(gfx-win32-demo-source-virtual PRIVATE gfx/src)
target_compile_definitions(gfx-win32-demo-source-virtual PRIVATE
  GFX_TARGET_VIRTUAL_WIN32=1)
if(MSVC)
  target_compile_options(gfx-win32-demo-source-virtual PRIVATE
    /FI${CMAKE_CURRENT_SOURCE_DIR}/gfx/src/gfx/win32emu/Win32Redirect.hpp)
endif()

add_executable(gfx-win32-demo-native WIN32
  gfx/src/samples/win32_demo/Win32DemoNativeMain.cpp
  $<TARGET_OBJECTS:gfx-win32-demo-source-native>)
target_include_directories(gfx-win32-demo-native PRIVATE gfx/src)
target_link_libraries(gfx-win32-demo-native PRIVATE user32)

add_executable(gfx-win32-demo-virtual-tests
  gfx/tests/Win32DemoVirtualTests.cpp
  $<TARGET_OBJECTS:gfx-win32-demo-source-virtual>)
target_include_directories(gfx-win32-demo-virtual-tests PRIVATE gfx/src)
target_link_libraries(gfx-win32-demo-virtual-tests PRIVATE gfx-win32emu)

add_executable(gfx-dock-headless-tests
  gfx/tests/DockHeadlessTests.cpp)
target_link_libraries(gfx-dock-headless-tests PRIVATE gfx-headless-vm)

# One real canvas HWND presents the virtual desktop. Every dock host, pane,
# focus/capture transition and pointer event inside it still belongs to GfxVM.
add_executable(gfx-dock-sandbox-viewer WIN32
  gfx/src/gfx/dock/NatsuDockSandboxViewer.cpp)
target_link_libraries(gfx-dock-sandbox-viewer PRIVATE
  gfx-headless-vm user32 gdi32)
target_compile_definitions(gfx-dock-sandbox-viewer PRIVATE
  WINVER=0x0A00 _WIN32_WINNT=0x0A00 UNICODE _UNICODE NOMINMAX)

# Existing Windows-2000-like gfx desktop with Natsu hosted as another virtual
# application beside Explorer, Notepad and Panit.ent. The executable owns one
# physical canvas HWND; EnvBase and the nested dock backend own the visible OS.
add_executable(gfx-virtual-desktop WIN32
  gfx/src/main.cpp
  gfx/src/precomp.cpp
  gfx/src/win32glue.cpp
  gfx/src/win32/Base.cpp
  gfx/src/win32/ComboBox.cpp
  gfx/src/win32/Dialog.cpp
  gfx/src/win32/DynamicDLL.cpp
  gfx/src/win32/DynamicLayout.cpp
  gfx/src/win32/ImageList.cpp
  gfx/src/win32/ListView.cpp
  gfx/src/win32/Toolbar.cpp
  gfx/src/win32/Util.cpp
  gfx/src/win32/Window.cpp
  gfx/src/win32/WindowMap.cpp
  gfx/src/gfx/shell/apps/win32_demo/Win32DemoApp.hpp
  gfx/src/gfx/shell/apps/win32_demo/Win32DemoApp.inl
  $<TARGET_OBJECTS:gfx-win32-demo-source-virtual>)
target_include_directories(gfx-virtual-desktop PRIVATE gfx/src)
target_link_libraries(gfx-virtual-desktop PRIVATE
  gfx-headless-vm gfx-win32emu user32 gdi32 comctl32 gdiplus)
target_compile_definitions(gfx-virtual-desktop PRIVATE
  GFX_ENABLE_NATSU_DOCK_LAB=1
  GFX_ENABLE_WIN32_DEMO=1
  WINVER=0x0A00 _WIN32_WINNT=0x0A00 UNICODE _UNICODE NOMINMAX)

if(MSVC)
  foreach(target gfx-natsu-dock-core gfx-headless-vm gfx-win32emu
      gfx-win32-projection-app-native gfx-win32-projection-app-virtual
      gfx-win32-projection-native gfx-win32-projection-virtual
      gfx-win32-demo-source-native gfx-win32-demo-source-virtual
      gfx-win32-demo-native gfx-win32-demo-virtual-tests
      gfx-dock-headless-tests gfx-dock-sandbox-viewer gfx-virtual-desktop)
    target_compile_options(${target} PRIVATE /utf-8 /W4 /permissive- /EHsc)
  endforeach()
endif()

enable_testing()
add_test(NAME gfx-dock-headless COMMAND gfx-dock-headless-tests)
add_test(NAME gfx-win32-projection-virtual COMMAND gfx-win32-projection-virtual)
add_test(NAME gfx-win32-demo-virtual COMMAND gfx-win32-demo-virtual-tests)
