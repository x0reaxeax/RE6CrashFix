/// RE6CrashFix - 
/// Fixes crash in Steam version of RE6, caused by lack of bound checking 
///  during enumeration of more than 256 display modes.
/// 
/// https://github.com/x0reaxeax/RE6CrashFix
/// 
/// MIT License
/// 
/// Copyright (c) 2026 x0reaxeax
/// 
/// Permission is hereby granted, free of charge, to any person obtaining a copy
/// of this software and associated documentation files(the "Software"), to deal
/// in the Software without restriction, including without limitation the rights
/// to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
/// copies of the Software, and to permit persons to whom the Software is
/// furnished to do so, subject to the following conditions :
/// 
/// The above copyright notice and this permission notice shall be included in all
/// copies or substantial portions of the Software.
/// 
/// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
/// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
/// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
/// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
/// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
/// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
/// SOFTWARE.

#include "d3def.hpp"
#include "config.hpp"

#include <Windows.h>

#include <cstdio>
#include <vector>
#include <atomic>

typedef uint8_t ubool;

GLOBAL HMODULE  g_hTargetBackend = nullptr;                 // Target D3D9 (either system or DXVK or whatever)
GLOBAL std::vector<D3DDISPLAYMODE> g_vDisplayModes{};       // Filtered display modes

bool HookD3D9Object(
    _In_ IDirect3D9* pD3D9
);

HMODULE LoadD3D9(void);

static PFN_GetAdapterModeCount g_RealGetAdapterModeCount = nullptr;
static PFN_EnumAdapterModes g_RealEnumAdapterModes = nullptr;

/// <summary>
///  Hooked Direct3DCreate9 proc, which loads real system's D3D9.DLL, and hooks required vtable entries.
/// </summary>
/// <param name="SDKVersion">Direct3D SDK version</param>
/// <returns>
///  Pointer to IDirect3D9 interface on success, nullptr on failure. 
///  Note that failure to hook will not cause this function to fail, but will be logged in the log file.
/// </returns>
EXTERN_C IDirect3D9* WINAPI Direct3DCreate9(
    UINT SDKVersion
) {
    if (nullptr == LoadD3D9()) {
        LogLine(L"LoadSystemD3D9 failed");
        return nullptr;
    }

    PVOID pDirect3DCreate9 = GetProcAddress(
        g_hTargetBackend,
        "Direct3DCreate9"
    );

    if (nullptr == pDirect3DCreate9) {
        LogLine(L"Failed to resolve Direct3DCreate9 from system d3d9.dll");
        return nullptr;
    }

    PFN_Direct3DCreate9 pfnDirect3DCreate9 = 
        reinterpret_cast<PFN_Direct3DCreate9>(pDirect3DCreate9);

    if (nullptr == pfnDirect3DCreate9) {
        LogLine(L"Failed to resolve Direct3DCreate9 from system d3d9.dll");
        return nullptr;
    }

    IDirect3D9* pD3D9 = pfnDirect3DCreate9(SDKVersion);
    if (nullptr == pD3D9) {
        LogLine(L"Real Direct3DCreate9 returned NULL");
        return nullptr;
    }

    if (!HookD3D9Object(pD3D9)) {
        LogLine(L"HookD3D9Object failed");
    } else {
        LogLine(L"HookD3D9Object succeeded");
    }

    return pD3D9;
}

/// <summary>
///  Hooked GetAdapterModeCount proc, which clamps and filters display modes, based on a config file.
/// </summary>
/// <param name="This">this*</param>
/// <param name="Adapter">Target adapter index</param>
/// <param name="Format">Target display format</param>
/// <returns>
///  Clamped display mode count on success, 0 on failure.
/// </returns>
UINT STDMETHODCALLTYPE Hook_GetAdapterModeCount(
    IDirect3D9* This,
    UINT Adapter,
    D3DFORMAT Format
) {
    if (nullptr == g_RealGetAdapterModeCount) {
        LogLine(L"g_RealGetAdapterModeCount is null in Hooked_GetAdapterModeCount");
        return 0;
    }

    UINT uModeCount = g_RealGetAdapterModeCount(This, Adapter, Format);

    WCHAR wszBuf[256] = { 0 };
    wsprintfW(
        wszBuf,
        L"GetAdapterModeCount(This=%p, Adapter=%u, Format=%u) -> %u",
        This,
        Adapter,
        (UINT)Format,
        uModeCount
    );
    LogLine(wszBuf);

    // the game only queries for D3DFMT_X8R8G8B8 modes, see disasm below
    if (D3DFMT_X8R8G8B8 != Format) {
        MessageBoxA(
            nullptr,
            "Unexpected format passed to GetAdapterModeCount hook. Expected D3DFMT_X8R8G8B8.",
            "RE6 Crash Fix",
            MB_ICONERROR
        );
        ExitProcess(EXIT_FAILURE);
    }

    LocalConfig::Config modeConfig = LocalConfig::LoadConfig();

    g_vDisplayModes.clear();
    for (UINT i = 0; i < uModeCount; i++) {
        if (g_vDisplayModes.size() >= 256) {
            break;
        }

        D3DDISPLAYMODE displayMode{};
        HRESULT hr = g_RealEnumAdapterModes(
            This, 
            Adapter, 
            Format, 
            i, 
            &displayMode
        );
        if (FAILED(hr)) {
            continue;
        }

        if (
            displayMode.Width != modeConfig.dwDisplayWidth 
            || 
            displayMode.Height != modeConfig.dwDisplayHeight
        ) {
            continue;
        }

        g_vDisplayModes.push_back(displayMode);
    }

    uModeCount = static_cast<UINT>(g_vDisplayModes.size());

    return uModeCount;
}

/**
* loc_F427F0:
*   mov     eax, [ebx+108h]                 ; load the obj pointer
*   mov     ecx, [eax]                      ; vtable pointer
*   ...                                     ; args (right to left)
*   lea     edx, [esp+0C4h+pMode]           ; &pMode
*   push    edx
*   mov     edx, [esp+0C8h+modeEnumIndex]   ; mode enum idx
*   push    edx
*   push    16h                             ; format (D3DFMT_X8R8G8B8)
*   push    edi                             ; adapter idx
*   push    eax                             ; this
*   mov     eax, [ecx+1Ch]                  ; (0x1C / sizeof(void*)) == 7 -> EnumAdapterModes
*   call    eax
* 
* -----------------------------------------------------------------------------------------------
* 
* IDirect3D9* pD3D9 = *(IDirect3D9**)((BYTE*)ebx + 0x108);
* D3DDISPLAYMODE mode{};
* 
* HRESULT hr = pD3D9->EnumAdapterModes(
*     edi,
*     D3DFMT_X8R8G8B8,
*     modeEnumIndex,
*     &mode
* );
* 
*/

/// <summary>
///  Hooked EnumAdapterModes proc, which returns clamped and filtered display modes, based on a config file.
/// </summary>
/// <param name="This">this*</param>
/// <param name="Adapter">Target adapter index</param>
/// <param name="Format">Target display format</param>
/// <param name="Mode">Target display mode index</param>
/// <param name="pMode">Pointer to receive the display mode</param>
/// <returns>HRESULT indicating success or failure</returns>
HRESULT STDMETHODCALLTYPE Hook_EnumAdapterModes(
    IDirect3D9* This,
    UINT Adapter,
    D3DFORMAT Format,
    UINT Mode,
    D3DDISPLAYMODE* pMode
) {
    if (nullptr == g_RealEnumAdapterModes) {
        LogLine(L"g_RealEnumAdapterModes is null in Hooked_EnumAdapterModes");
        return E_FAIL;
    }

    if (nullptr == pMode) {
        return D3DERR_INVALIDCALL;
    }

    if (0 == g_vDisplayModes.size()) {
        return D3DERR_INVALIDCALL;
    }

    if (Mode >= g_vDisplayModes.size()) {
        return D3DERR_INVALIDCALL;
    }

    *pMode = g_vDisplayModes[Mode];
    return D3D_OK;
}

/// <summary>
///  Hooks the GetAdapterModeCount and EnumAdapterModes entries of the IDirect3D9 vtable, 
///   to clamp and filter display modes based on a config file.
/// </summary>
/// <param name="pD3D9">Pointer to the IDirect3D9 object</param>
/// <returns>
///  True if the hooks were successfully installed, false otherwise
/// </returns>
bool HookD3D9Object(
    _In_ IDirect3D9* pD3D9
) {
    if (nullptr == pD3D9) {
        return false;
    }

    void*** pppVtable = reinterpret_cast<void***>(pD3D9);
    if (nullptr == pppVtable || nullptr == *pppVtable) {
        return false;
    }

    void** ppVtable = *pppVtable;

    DWORD dwOldProtect = 0;
    if (!VirtualProtect(
        &ppVtable[IDX_GetAdapterModeCount],
        (sizeof(void*) * 2),
        PAGE_EXECUTE_READWRITE,
        &dwOldProtect
    )) {
        return false;
    }

    if (
        ppVtable[IDX_GetAdapterModeCount] == reinterpret_cast<void*>(&Hook_GetAdapterModeCount) 
        ||
        ppVtable[IDX_EnumAdapterModes] == reinterpret_cast<void*>(&Hook_EnumAdapterModes)
    ) {
        // already hooked, bozo
        return true;
    }

    g_RealGetAdapterModeCount = reinterpret_cast<PFN_GetAdapterModeCount>(
        ppVtable[IDX_GetAdapterModeCount]
    );

    g_RealEnumAdapterModes = reinterpret_cast<PFN_EnumAdapterModes>(
        ppVtable[IDX_EnumAdapterModes]
    );

    ppVtable[IDX_GetAdapterModeCount] =
        reinterpret_cast<void*>(&Hook_GetAdapterModeCount);

    ppVtable[IDX_EnumAdapterModes] =
        reinterpret_cast<void*>(&Hook_EnumAdapterModes);

    DWORD dwDummy = 0;
    VirtualProtect(
        &ppVtable[IDX_GetAdapterModeCount],
        (sizeof(void*) * 2),
        dwOldProtect,
        &dwDummy
    );

    return true;
}

BOOL WINAPI DllMain(
    HINSTANCE hinstDLL,
    DWORD fdwReason,
    LPVOID lpvReserved
) {
    UNREFERENCED_PARAMETER(hinstDLL);
    UNREFERENCED_PARAMETER(lpvReserved);
    UNREFERENCED_PARAMETER(fdwReason);
    return TRUE;
}