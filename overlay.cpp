#include "overlay.h"
#include <d3dcompiler.h>
#include <dwmapi.h>
#include <uxtheme.h>   // MARGINS
#include <cstring>

#ifdef USE_IMGUI
#include "imgui.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
#endif

namespace {
template <class T> void Release(T*& p) { if (p) { p->Release(); p = nullptr; } }

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
#ifdef USE_IMGUI
    if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return 1;
#endif
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

const char* kShader = R"(
struct V { float2 pos : POSITION; float4 col : COLOR; };
struct P { float4 pos : SV_POSITION; float4 col : COLOR; };
P vs(V v) { P p; p.pos = float4(v.pos, 0, 1); p.col = v.col; return p; }
float4 ps(P p) : SV_TARGET { return p.col; }
)";
}

Overlay::~Overlay() {
    Release(raster_); Release(buffer_); Release(layout_); Release(ps_); Release(vs_);
    Release(target_); Release(swapChain_); Release(context_); Release(device_);
    if (hwnd_) DestroyWindow(hwnd_);
}

bool Overlay::Init(HINSTANCE instance) {
    SetProcessDPIAware();   // use physical pixels on scaled displays
    return CreateOverlayWindow(instance) && CreateDevice() && CreatePipeline();
}

bool Overlay::CreateOverlayWindow(HINSTANCE instance) {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"UiOverlayWindow";
    if (!RegisterClassExW(&wc)) return false;

    width_ = GetSystemMetrics(SM_CXSCREEN);
    height_ = GetSystemMetrics(SM_CYSCREEN);
    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        wc.lpszClassName, L"UI Test Overlay", WS_POPUP,
        0, 0, width_, height_, nullptr, nullptr, instance, nullptr);
    if (!hwnd_) return false;

    SetLayeredWindowAttributes(hwnd_, 0, 255, LWA_ALPHA);
    MARGINS margins = { -1, -1, -1, -1 };
    if (FAILED(DwmExtendFrameIntoClientArea(hwnd_, &margins))) return false;
    ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    return true;
}

bool Overlay::CreateDevice() {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = width_;
    sd.BufferDesc.Height = height_;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd_;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;   // keeps DWM alpha working

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
        D3D11_SDK_VERSION, &sd, &swapChain_, &device_, nullptr, &context_);
    if (FAILED(hr)) return false;

    ID3D11Texture2D* back = nullptr;
    if (FAILED(swapChain_->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                     reinterpret_cast<void**>(&back)))) return false;
    hr = device_->CreateRenderTargetView(back, nullptr, &target_);
    back->Release();
    return SUCCEEDED(hr);
}

bool Overlay::CreatePipeline() {
    ID3DBlob *vsBlob = nullptr, *psBlob = nullptr;
    auto compile = [](const char* entry, const char* model, ID3DBlob** out) {
        return SUCCEEDED(D3DCompile(kShader, std::strlen(kShader), nullptr, nullptr, nullptr,
                                    entry, model, 0, 0, out, nullptr));
    };
    bool ok = compile("vs", "vs_4_0", &vsBlob) && compile("ps", "ps_4_0", &psBlob);

    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    ok = ok
        && SUCCEEDED(device_->CreateVertexShader(vsBlob->GetBufferPointer(),
                     vsBlob->GetBufferSize(), nullptr, &vs_))
        && SUCCEEDED(device_->CreatePixelShader(psBlob->GetBufferPointer(),
                     psBlob->GetBufferSize(), nullptr, &ps_))
        && SUCCEEDED(device_->CreateInputLayout(elements, 2, vsBlob->GetBufferPointer(),
                     vsBlob->GetBufferSize(), &layout_));
    Release(vsBlob);
    Release(psBlob);
    if (!ok) return false;

    D3D11_BUFFER_DESC bd = {};
    bd.ByteWidth = sizeof(Vertex) * kMaxVertices;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    D3D11_RASTERIZER_DESC rd = {};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;

    return SUCCEEDED(device_->CreateBuffer(&bd, nullptr, &buffer_))
        && SUCCEEDED(device_->CreateRasterizerState(&rd, &raster_));
}

bool Overlay::PumpMessages() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

void Overlay::SetInteractive(bool enabled) {
    LONG_PTR style = GetWindowLongPtrW(hwnd_, GWL_EXSTYLE);
    if (enabled) style &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT);
    else style |= WS_EX_TRANSPARENT;
    SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, style);
}

void Overlay::BeginFrame() {
    const float clear[4] = { 0, 0, 0, 0 };
    context_->OMSetRenderTargets(1, &target_, nullptr);
    context_->ClearRenderTargetView(target_, clear);
    vertices_.clear();
}

void Overlay::Push(float px, float py, D3DCOLOR c) {
    const float a = ((c >> 24) & 255) / 255.0f;
    // DWM expects premultiplied alpha.
    vertices_.push_back({ px / width_ * 2.0f - 1.0f, 1.0f - py / height_ * 2.0f,
        ((c >> 16) & 255) / 255.0f * a, ((c >> 8) & 255) / 255.0f * a,
        (c & 255) / 255.0f * a, a });
}

void Overlay::DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color) {
    if (vertices_.size() + 2 > kMaxVertices) Flush();
    Push(x1, y1, color);
    Push(x2, y2, color);
}

void Overlay::DrawBox(float x, float y, float w, float h, D3DCOLOR color) {
    DrawLine(x, y, x + w, y, color);
    DrawLine(x + w, y, x + w, y + h, color);
    DrawLine(x + w, y + h, x, y + h, color);
    DrawLine(x, y + h, x, y, color);
}

void Overlay::Flush() {
    if (vertices_.empty()) return;
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(context_->Map(buffer_, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        std::memcpy(mapped.pData, vertices_.data(), vertices_.size() * sizeof(Vertex));
        context_->Unmap(buffer_, 0);

        const UINT stride = sizeof(Vertex), offset = 0;
        D3D11_VIEWPORT vp = { 0, 0, float(width_), float(height_), 0, 1 };
        context_->RSSetViewports(1, &vp);
        context_->RSSetState(raster_);
        context_->OMSetBlendState(nullptr, nullptr, 0xffffffff);
        context_->IASetInputLayout(layout_);
        context_->IASetVertexBuffers(0, 1, &buffer_, &stride, &offset);
        context_->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
        context_->VSSetShader(vs_, nullptr, 0);
        context_->PSSetShader(ps_, nullptr, 0);
        context_->Draw(static_cast<UINT>(vertices_.size()), 0);
    }
    vertices_.clear();
}

void Overlay::Present() { swapChain_->Present(1, 0); }   // vsync
