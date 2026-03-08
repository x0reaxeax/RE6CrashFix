// these we dont give a f about

#include <Windows.h>
#include "d3def.hpp"

#include <string>

#define DLLEXPORT EXTERN_C

extern GLOBAL HMODULE g_hSystemD3D9;

LPVOID LoadD3D9(void) {
    if (nullptr != g_hSystemD3D9) {
        return g_hSystemD3D9;
    }

    LPCWSTR wszRealModulePath = L"C:\\Windows\\SYSWOW64\\d3d9.dll";
    g_hSystemD3D9 = LoadLibraryW(wszRealModulePath);

    if (nullptr == g_hSystemD3D9) {
        MessageBoxW(
            nullptr,
            (L"Failed to load system d3d9.dll from " + std::wstring(wszRealModulePath)).c_str(),
            L"RE6 Crash Fix",
            MB_ICONERROR
        );
        ExitProcess(EXIT_FAILURE);
    }

    return g_hSystemD3D9;
}

FARPROC ResolveD3D9Proc(
    _In_ LPCSTR szProcName
) {
    if (nullptr == LoadD3D9()) {
        return nullptr;
    }

    FARPROC pfnProc = GetProcAddress(
        g_hSystemD3D9,
        szProcName
    );

    if (nullptr == pfnProc) {
        MessageBoxW(
            nullptr,
            (L"Failed to resolve " + std::wstring(szProcName, szProcName + strlen(szProcName)) + L" from system d3d9.dll").c_str(),
            L"RE6 Crash Fix",
            MB_ICONERROR
        );
        ExitProcess(EXIT_FAILURE);
    }
    return pfnProc;
}

DLLEXPORT void WINAPI D3DPERF_SetOptions(
    DWORD dwOptions
) {
    typedef void (WINAPI* PFN_D3DPERF_SetOptions)(DWORD dwOptions);
    static PFN_D3DPERF_SetOptions pfnD3DPERF_SetOptions = nullptr;

    if (nullptr == pfnD3DPERF_SetOptions) {
        pfnD3DPERF_SetOptions = reinterpret_cast<PFN_D3DPERF_SetOptions>(
            ResolveD3D9Proc("D3DPERF_SetOptions")
        );
    }

    pfnD3DPERF_SetOptions(dwOptions);
}

DLLEXPORT DWORD WINAPI D3DPERF_GetStatus(void) {
    typedef DWORD (WINAPI* PFN_D3DPERF_GetStatus)(void);
    static PFN_D3DPERF_GetStatus pfnD3DPERF_GetStatus = nullptr;
    if (nullptr == pfnD3DPERF_GetStatus) {
        pfnD3DPERF_GetStatus = reinterpret_cast<PFN_D3DPERF_GetStatus>(
            ResolveD3D9Proc("D3DPERF_GetStatus")
        );
    }
    return pfnD3DPERF_GetStatus();
}

