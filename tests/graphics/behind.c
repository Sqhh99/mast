// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// A game with Direct3D 11 that has the screen for itself, as DARK SOULS III does it: once another program is in front it gives the screen back,
// minimizes its window, again with each picture that it goes on to draw, and it takes all of that back when the person comes back. What it draws is
// green, and its window's own background is white. See behind.sh, which looks at it meanwhile.
#define COBJMACROS
#include <windows.h>
#include <d3d11.h>
#include <stdio.h>

static int front = 1;
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_ACTIVATEAPP) front = a != 0;
    return DefWindowProcW(w, m, a, b);
}
#define TRY(x) do { HRESULT r_ = (x); if (FAILED(r_)) { printf("FAILED: %s: %lx\n", #x, (unsigned long)r_); return 1; } } while (0)

int main(void) {
    WNDCLASSW c = { .lpfnWndProc = proc, .hInstance = GetModuleHandleW(NULL), .hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH), .lpszClassName = L"behind" };
    RegisterClassW(&c);
    HWND w = CreateWindowExW(0, L"behind", L"Behind", WS_POPUP | WS_VISIBLE, 0, 0, 1280, 720, NULL, NULL, c.hInstance, NULL);
    DXGI_SWAP_CHAIN_DESC how = { .BufferDesc = { .Width = 1280, .Height = 720, .Format = DXGI_FORMAT_R8G8B8A8_UNORM }, .SampleDesc = { 1, 0 },
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT, .BufferCount = 2, .OutputWindow = w, .Windowed = TRUE, .Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH };
    IDXGISwapChain *chain;
    ID3D11Device *device;
    ID3D11DeviceContext *context;
    TRY(D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, NULL, 0, D3D11_SDK_VERSION, &how, &chain, &device, NULL, &context));
    TRY(IDXGISwapChain_SetFullscreenState(chain, TRUE, NULL));
    int has = 1, goings = 0, comings = 0;
    HWND other = NULL;
    for (DWORD began = GetTickCount(); GetTickCount() - began < 9000;) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
        if (has && !front) { has = 0; goings++; IDXGISwapChain_SetFullscreenState(chain, FALSE, NULL); ShowWindow(w, SW_MINIMIZE); }
        if (!has && front) { has = 1; comings++; ShowWindow(w, SW_RESTORE); TRY(IDXGISwapChain_SetFullscreenState(chain, TRUE, NULL)); }
        if (!has) ShowWindow(w, SW_MINIMIZE);
        // Another window comes and goes meanwhile, as those of Steam do: engines look at theirs again then.
        if (!has && !other) { other = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 20, 20, NULL, NULL, c.hInstance, NULL); ShowWindow(other, SW_SHOWNOACTIVATE); DestroyWindow(other); }
        static const float green[] = { 0, 1, 0, 1 };
        ID3D11Texture2D *back;
        ID3D11RenderTargetView *view;
        TRY(IDXGISwapChain_ResizeBuffers(chain, 0, 0, 0, DXGI_FORMAT_UNKNOWN, how.Flags));
        TRY(IDXGISwapChain_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&back));
        TRY(ID3D11Device_CreateRenderTargetView(device, (ID3D11Resource *)back, NULL, &view));
        ID3D11DeviceContext_ClearRenderTargetView(context, view, green);
        ID3D11RenderTargetView_Release(view);
        ID3D11Texture2D_Release(back);
        TRY(IDXGISwapChain_Present(chain, 1, 0));
    }
    printf("went %d, came %d, minimized %d\n", goings, comings, IsIconic(w));
    IDXGISwapChain_SetFullscreenState(chain, FALSE, NULL);
    fflush(stdout);
    ExitProcess(goings != 1 || comings != 1 || IsIconic(w));
}
