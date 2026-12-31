// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// enlarge API: a program that draws 960x540 for a window of 1280x720, with Direct3D 11 or 12, for four seconds. Each quarter of the picture has a
// colour of its own, with stripes across it. See enlarge.sh.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>

enum { WIDTH = 960, HEIGHT = 540, ROW = WIDTH * 4 };
static unsigned picture[HEIGHT][WIDTH];
#define TRY(x) do { HRESULT r_ = (x); if (FAILED(r_)) { printf("FAILED: %s: %lx\n", #x, (unsigned long)r_); return 1; } } while (0)

int main(int count, char **arguments) {
    int api = count > 1 ? atoi(arguments[1]) : 12;
    static const unsigned colours[] = { 0xFF2020C0, 0xFF20C020, 0xFFC02020, 0xFFC0C0C0 };
    for (int y = 0; y < HEIGHT; y++) for (int x = 0; x < WIDTH; x++) {
        int away = x > WIDTH / 2 - 120 && x < WIDTH / 2 + 120;
        picture[y][x] = away && (x + 2 * y) / 9 % 2 ? 0xFF000000 : colours[(y >= HEIGHT / 2) * 2 + (x >= WIDTH / 2)];
    }
    WNDCLASSA kind = { .lpfnWndProc = DefWindowProcA, .lpszClassName = "enlarge" };
    RegisterClassA(&kind);
    RECT r = { 0, 0, 1280, 720 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
    HWND window = CreateWindowA("enlarge", "enlarge", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, r.right - r.left, r.bottom - r.top, 0, 0, 0, 0);

    IDXGIFactory2 *factory;
    IDXGISwapChain1 *chain;
    IDXGISwapChain3 *third;
    DXGI_SWAP_CHAIN_DESC1 how = { .Width = WIDTH, .Height = HEIGHT, .Format = DXGI_FORMAT_R8G8B8A8_UNORM, .SampleDesc = { 1, 0 },
        .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT, .BufferCount = 3, .Scaling = DXGI_SCALING_STRETCH, .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD };
    TRY(CreateDXGIFactory1(&IID_IDXGIFactory2, (void **)&factory));
    ID3D11Device *eleven = 0;
    ID3D11DeviceContext *context = 0;
    ID3D12Device *twelve = 0;
    ID3D12CommandQueue *queue = 0;
    ID3D12CommandAllocator *allocator = 0;
    ID3D12GraphicsCommandList *list = 0;
    ID3D12Resource *source = 0;
    ID3D12Fence *fence = 0;
    HANDLE done = CreateEventA(0, 0, 0, 0);
    if (api == 11) {
        TRY(D3D11CreateDevice(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &eleven, 0, &context));
        TRY(IDXGIFactory2_CreateSwapChainForHwnd(factory, (IUnknown *)eleven, window, &how, 0, 0, &chain));
    } else {
        D3D12_COMMAND_QUEUE_DESC plain = { 0 };
        D3D12_HEAP_PROPERTIES upload = { .Type = D3D12_HEAP_TYPE_UPLOAD };
        D3D12_RESOURCE_DESC buffer = { .Dimension = D3D12_RESOURCE_DIMENSION_BUFFER, .Width = (UINT64)((ROW + 255) & ~255) * HEIGHT, .Height = 1, .DepthOrArraySize = 1,
            .MipLevels = 1, .SampleDesc = { 1, 0 }, .Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR };
        void *to;
        TRY(D3D12CreateDevice(0, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&twelve));
        TRY(ID3D12Device_CreateCommandQueue(twelve, &plain, &IID_ID3D12CommandQueue, (void **)&queue));
        TRY(IDXGIFactory2_CreateSwapChainForHwnd(factory, (IUnknown *)queue, window, &how, 0, 0, &chain));
        TRY(ID3D12Device_CreateCommandAllocator(twelve, 0, &IID_ID3D12CommandAllocator, (void **)&allocator));
        TRY(ID3D12Device_CreateCommandList(twelve, 0, 0, allocator, 0, &IID_ID3D12GraphicsCommandList, (void **)&list));
        TRY(ID3D12GraphicsCommandList_Close(list));
        TRY(ID3D12Device_CreateFence(twelve, 0, 0, &IID_ID3D12Fence, (void **)&fence));
        TRY(ID3D12Device_CreateCommittedResource(twelve, &upload, 0, &buffer, D3D12_RESOURCE_STATE_GENERIC_READ, 0, &IID_ID3D12Resource, (void **)&source));
        TRY(ID3D12Resource_Map(source, 0, 0, &to));
        for (int y = 0; y < HEIGHT; y++) memcpy((char *)to + (size_t)((ROW + 255) & ~255) * y, picture[y], ROW);
        ID3D12Resource_Unmap(source, 0, 0);
    }
    TRY(IDXGISwapChain1_QueryInterface(chain, &IID_IDXGISwapChain3, (void **)&third));

    UINT64 frame = 0;
    for (DWORD began = GetTickCount(); GetTickCount() - began < 4000; frame++) {
        MSG m;
        while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        if (api == 11) {
            ID3D11Texture2D *back;
            TRY(IDXGISwapChain1_GetBuffer(chain, 0, &IID_ID3D11Texture2D, (void **)&back));
            ID3D11DeviceContext_UpdateSubresource(context, (ID3D11Resource *)back, 0, 0, picture, ROW, 0);
            ID3D11Texture2D_Release(back);
            TRY(IDXGISwapChain1_Present(chain, 1, 0));
            continue;
        }
        ID3D12Resource *back;
        TRY(IDXGISwapChain1_GetBuffer(chain, IDXGISwapChain3_GetCurrentBackBufferIndex(third), &IID_ID3D12Resource, (void **)&back));
        TRY(ID3D12CommandAllocator_Reset(allocator));
        TRY(ID3D12GraphicsCommandList_Reset(list, allocator, 0));
        D3D12_RESOURCE_BARRIER b = { .Transition = { back, 0, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_DEST } };
        D3D12_TEXTURE_COPY_LOCATION to = { back, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX }, from = { source, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
        from.PlacedFootprint.Footprint = (D3D12_SUBRESOURCE_FOOTPRINT){ DXGI_FORMAT_R8G8B8A8_UNORM, WIDTH, HEIGHT, 1, (ROW + 255) & ~255 };
        ID3D12GraphicsCommandList_ResourceBarrier(list, 1, &b);
        ID3D12GraphicsCommandList_CopyTextureRegion(list, &to, 0, 0, 0, &from, 0);
        b.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST, b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        ID3D12GraphicsCommandList_ResourceBarrier(list, 1, &b);
        TRY(ID3D12GraphicsCommandList_Close(list));
        ID3D12CommandQueue_ExecuteCommandLists(queue, 1, (ID3D12CommandList **)&list);
        ID3D12Resource_Release(back);
        TRY(IDXGISwapChain1_Present(chain, 1, 0));
        TRY(ID3D12CommandQueue_Signal(queue, fence, frame + 1));
        TRY(ID3D12Fence_SetEventOnCompletion(fence, frame + 1, done));
        if (WaitForSingleObject(done, 5000)) { printf("FAILED: picture %d is never done\n", (int)frame); return 1; }
    }
    printf("ok: %d pictures\n", (int)frame);
    return frame < 60;
}
