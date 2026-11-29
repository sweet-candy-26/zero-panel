@echo off
setlocal
rem Usage: build.bat [imgui]
if "%MINGW_DIR%"=="" set "MINGW_DIR=C:\msys64\mingw64"
if not exist "%MINGW_DIR%\bin\g++.exe" (
    echo g++ not found. Set MINGW_DIR to your 64-bit MinGW folder.
    exit /b 1
)
set "PATH=%MINGW_DIR%\bin;%PATH%"
set IMGUI=OFF
if /i "%~1"=="imgui" set IMGUI=ON

cmake -S "%~dp0." -B "%~dp0build" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++ -DUSE_IMGUI=%IMGUI% || exit /b 1
mingw32-make -C "%~dp0build" -j%NUMBER_OF_PROCESSORS% || exit /b 1
echo Built: %~dp0build\UiOverlay.exe
