cmake_minimum_required(VERSION 3.16)
project(UiOverlay LANGUAGES CXX)

if(NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "A 64-bit MinGW-w64 compiler is required.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(USE_IMGUI "Build the Dear ImGui menu" OFF)

add_executable(UiOverlay WIN32 main.cpp overlay.cpp)
target_compile_definitions(UiOverlay PRIVATE UNICODE _UNICODE NOMINMAX)
target_compile_options(UiOverlay PRIVATE -Wall -Wextra)
target_link_libraries(UiOverlay PRIVATE d3d11 dxgi d3dcompiler dwmapi user32 gdi32)
target_link_options(UiOverlay PRIVATE -static -static-libgcc -static-libstdc++)

if(USE_IMGUI)
    set(IMGUI ${CMAKE_SOURCE_DIR}/third_party/imgui)
    target_sources(UiOverlay PRIVATE
        ${IMGUI}/imgui.cpp ${IMGUI}/imgui_draw.cpp
        ${IMGUI}/imgui_tables.cpp ${IMGUI}/imgui_widgets.cpp
        ${IMGUI}/backends/imgui_impl_win32.cpp
        ${IMGUI}/backends/imgui_impl_dx11.cpp)
    target_include_directories(UiOverlay PRIVATE ${IMGUI} ${IMGUI}/backends)
    target_compile_definitions(UiOverlay PRIVATE USE_IMGUI)
endif()
