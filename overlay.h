#pragma once
#include <windows.h>
#include <d3d11.h>
#include <d3d9types.h>   // D3DCOLOR, D3DCOLOR_ARGB
#include <vector>

class Overlay {
public:
    ~Overlay();
    bool Init(HINSTANCE instance);
    bool PumpMessages();                 // false once WM_QUIT arrives
    void SetInteractive(bool enabled);   // false = click-through

    void BeginFrame();
    void DrawBox(float x, float y, float w, float h, D3DCOLOR color); // outline
    void DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color);
    void Flush();                        // submit queued shapes
    void Present();

    HWND Window() const { return hwnd_; }
    ID3D11Device* Device() const { return device_; }
    ID3D11DeviceContext* Context() const { return context_; }
    int Width() const { return width_; }
    int Height() const { return height_; }

private:
    struct Vertex { float x, y, r, g, b, a; };
    static constexpr UINT kMaxVertices = 8192;

    bool CreateOverlayWindow(HINSTANCE instance);
    bool CreateDevice();
    bool CreatePipeline();
    void Push(float px, float py, D3DCOLOR color);

    HWND hwnd_ = nullptr;
    int width_ = 0, height_ = 0;
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    IDXGISwapChain* swapChain_ = nullptr;
    ID3D11RenderTargetView* target_ = nullptr;
    ID3D11VertexShader* vs_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;
    ID3D11InputLayout* layout_ = nullptr;
    ID3D11Buffer* buffer_ = nullptr;
    ID3D11RasterizerState* raster_ = nullptr;
    std::vector<Vertex> vertices_;
};
