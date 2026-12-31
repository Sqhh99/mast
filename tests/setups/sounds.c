// Copyright 2026 MetalSharp
// SPDX-License-Identifier: AGPL-3.0-only
//
// tests/setups/sounds.c: a DLL that registers itself and needs DirectSound, as those of XACT do, which DirectX's setup registers. What it
// imports comes from an engine of Mast's, and regsvr32 has to find that one from C:\Windows\System32, where it lies itself.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

static HRESULT(WINAPI *volatile create)(LPCGUID, LPDIRECTSOUND *, LPUNKNOWN) = DirectSoundCreate;
__declspec(dllexport) HRESULT WINAPI DllRegisterServer(void) { return create ? S_OK : E_FAIL; }
