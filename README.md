# UI test / accessibility overlay

    UiOverlay/
      CMakeLists.txt  build.bat  main.cpp  overlay.h  overlay.cpp  README.md
      third_party/imgui/        (optional)

## Build
1. Install MSYS2, then in its MINGW64 shell:
   `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-make`
2. Run `build.bat`. For another toolchain location, first `set MINGW_DIR=C:\path\to\mingw64`.

## Dear ImGui
1. `git clone https://github.com/ocornut/imgui third_party/imgui`
2. Run `build.bat imgui`

## Keys
F1 menu (a placeholder box without ImGui), F2 focused-window outline, End quit.

## Limits
- Use windowed or borderless mode; exclusive fullscreen hides the overlay.
- Primary monitor only. Restart after a resolution change.
- While the ImGui menu is open the overlay takes mouse input; close it to click through.
