// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// tests/intel/mode.c: how a program rounds, whether tiny numbers count as 0 for it, and what its calculations have raised, all in MXCSR, stay
// its own through calls of Mast's functions and of an engine's, and Mast's functions don't calculate by it. See `mode_of_program` in
// host/intel/dispatch.s.
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <d3d12.h>
#include <stdio.h>
#include <xmmintrin.h>
static int bad; static void is(const char *n, unsigned a, unsigned b) { if (a != b) { bad++; printf("FAILED %s: %x, not %x\n", n, a, b); } }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM p, LPARAM l) { if (m == WM_USER) { unsigned was = _mm_getcsr(); _mm_setcsr((was & ~0x6000u) | 0x4000); return was; } return DefWindowProcA(w, m, p, l); }
int main(void) {
    ID3D12Device *d = 0; D3D12CreateDevice(0, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&d); HANDLE e = CreateEventA(0, 1, 0, 0);
    WNDCLASSA k = {.lpfnWndProc = proc, .lpszClassName = "mode"}; RegisterClassA(&k); HWND w = CreateWindowA("mode", "", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, 0, 0);
    volatile float tiny = 1e-40f, two = 2;
    for (int round = 0; round < 4; round++) for (int zero = 0; zero < 4; zero++) for (int flags = 0; flags < 64; flags += 9) {
        unsigned want = 0x1F80 | round << 13 | (zero & 1) << 15 | (zero & 2) << 5 | flags; char n[60]; sprintf(n, "mode %x", want);
        _mm_setcsr(want); GetSystemMetrics(0); is(n, _mm_getcsr(), want); SetEvent(e); WaitForSingleObject(e, 0); Sleep(0); is(n, _mm_getcsr(), want);
        if (d) { ID3D12Device_AddRef(d); is("AddRef", _mm_getcsr(), want); ID3D12Device_GetNodeCount(d); D3D12_FEATURE_DATA_D3D12_OPTIONS o; ID3D12Device_CheckFeatureSupport(d, D3D12_FEATURE_D3D12_OPTIONS, &o, sizeof o); ID3D12Device_Release(d); is("Direct3D", _mm_getcsr(), want); }
        float r = tiny * two; if (zero) is("flushed", r == 0, 1); else is("tiny", r != 0, 1);
        _mm_setcsr(want); is("a window's function sees it", (unsigned)SendMessageA(w, WM_USER, 0, 0) & 0xFFC0, want & 0xFFC0); is("and changes it", _mm_getcsr() & 0x6000, 0x4000);
    }
    _mm_setcsr(0x9FC0); volatile double t = atof("4.9e-324"); is("a tiny number is read under flush to zero", *(unsigned *)&t, 1);
    _mm_setcsr(0x1F80); printf("mode: %d wrong, %s Direct3D\n", bad, d ? "with" : "without"); return bad != 0;
}
