#include "overlay.h"
#include <dwmapi.h>

#ifdef USE_IMGUI
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#endif

namespace {
struct Settings {
    bool menu = false;
    bool windowOutline = true;
    bool crosshair = true;
    bool testBox = true;
};

// True only on the frame the key goes down.
bool Pressed(int key, bool& wasDown) {
    const bool down = (GetAsyncKeyState(key) & 0x8000) != 0;
    const bool edge = down && !wasDown;
    wasDown = down;
    return edge;
}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    Overlay overlay;
    if (!overlay.Init(instance)) {
        MessageBoxW(nullptr, L"Overlay initialisation failed.", L"UiOverlay", MB_ICONERROR);
        return 1;
    }

#ifdef USE_IMGUI
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplWin32_Init(overlay.Window());
    ImGui_ImplDX11_Init(overlay.Device(), overlay.Context());
#endif

    Settings s;
    bool f1 = false, f2 = false, end = false;

    while (overlay.PumpMessages()) {
        if (Pressed(VK_END, end)) break;
        if (Pressed(VK_F2, f2)) s.windowOutline = !s.windowOutline;
        if (Pressed(VK_F1, f1)) {
            s.menu = !s.menu;
#ifdef USE_IMGUI
            overlay.SetInteractive(s.menu);
#endif
        }

        overlay.BeginFrame();

        if (s.windowOutline) {
            HWND fg = GetForegroundWindow();
            RECT r;
            if (fg && fg != overlay.Window() && SUCCEEDED(DwmGetWindowAttribute(
                    fg, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r)))) {
                for (int i = 0; i < 3; ++i)   // 3 px thick
                    overlay.DrawBox(float(r.left + i), float(r.top + i),
                                    float(r.right - r.left - 2 * i),
                                    float(r.bottom - r.top - 2 * i),
                                    D3DCOLOR_ARGB(255, 255, 200, 0));
            }
        }

        POINT p;
        if (s.crosshair && GetCursorPos(&p)) {
            const D3DCOLOR cyan = D3DCOLOR_ARGB(200, 0, 255, 255);
            overlay.DrawLine(0, float(p.y), float(overlay.Width()), float(p.y), cyan);
            overlay.DrawLine(float(p.x), 0, float(p.x), float(overlay.Height()), cyan);
        }

        if (s.testBox)
            overlay.DrawBox(overlay.Width() / 2.0f - 100, overlay.Height() / 2.0f - 75,
                            200, 150, D3DCOLOR_ARGB(255, 0, 255, 0));

#ifndef USE_IMGUI
        if (s.menu)   // placeholder showing that F1 works
            overlay.DrawBox(20, 20, 240, 120, D3DCOLOR_ARGB(255, 255, 255, 255));
#endif
        overlay.Flush();

#ifdef USE_IMGUI
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        if (s.menu) {
            ImGui::Begin("Accessibility overlay (F1)");
            ImGui::Checkbox("Outline focused window (F2)", &s.windowOutline);
            ImGui::Checkbox("Cursor crosshair", &s.crosshair);
            ImGui::Checkbox("Test box", &s.testBox);
            ImGui::TextUnformatted("End = quit");
            ImGui::End();
        }
        ImGui::Render();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
#endif
        overlay.Present();
    }

#ifdef USE_IMGUI
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
#endif
    return 0;
}
