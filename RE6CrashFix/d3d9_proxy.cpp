// these we dont give a f about

#include <Windows.h>
#include "d3def.hpp"
#include "config.hpp"

#include <string>
#include <vector>

#define DLLEXPORT EXTERN_C

extern GLOBAL HMODULE g_hTargetBackend;

EXTERN_C FARPROC g_pfnOrdinal16 = nullptr;
EXTERN_C FARPROC g_pfnOrdinal28257 = nullptr;
EXTERN_C FARPROC g_pfnOrdinal28258 = nullptr;

GLOBAL STATIC INIT_ONCE g_ProxyInitOnce = INIT_ONCE_STATIC_INIT;

/// <summary>
///  Initialize nameless ordinals of target D3D9 backend.
/// </summary>
/// <param name="pInitOnce"></param>
/// <param name="pParameter"></param>
/// <param name="pContext"></param>
/// <returns></returns>
STATIC BOOL CALLBACK ProxyInitOnceCallback(
    _In_ PINIT_ONCE pInitOnce,
    _In_ PVOID pParameter,
    _Outptr_result_maybenull_ PVOID* pContext
) {
    UNREFERENCED_PARAMETER(pInitOnce);
    UNREFERENCED_PARAMETER(pParameter);
    UNREFERENCED_PARAMETER(pContext);

    if (nullptr != pContext) {
        *pContext = nullptr;
    }

    HMODULE hTargetBackend = reinterpret_cast<HMODULE>(pParameter);
    if (nullptr == hTargetBackend) {
        return FALSE;
    }

    g_pfnOrdinal16 = GetProcAddress(
        hTargetBackend,
        MAKEINTRESOURCEA(16)
    );

    g_pfnOrdinal28257 = GetProcAddress(
        hTargetBackend,
        MAKEINTRESOURCEA(28257)
    );

    g_pfnOrdinal28258 = GetProcAddress(
        hTargetBackend,
        MAKEINTRESOURCEA(28258)
    );

    return TRUE;
}


HMODULE LoadD3D9(void) {
    if (nullptr != g_hTargetBackend) {
        return g_hTargetBackend;
    }

    LocalConfig::Config localConfig = LocalConfig::LoadConfig();
    WCHAR wszRealModulePath[MAX_PATH_ON_DRUGS] = { 0 };

    if (0 == MultiByteToWideChar(
        CP_UTF8,
        0,
        localConfig.szD3DTargetPath.c_str(),
        -1,
        wszRealModulePath,
        MAX_PATH_ON_DRUGS
    )) {
        MessageBoxW(
            nullptr,
            L"Failed to convert d3d9.dll path from UTF-8 to wide string",
            L"RE6 Crash Fix",
            MB_ICONERROR
        );
     
        ExitProcess(EXIT_FAILURE);
    }
 
    g_hTargetBackend = LoadLibraryW(wszRealModulePath);

    if (nullptr == g_hTargetBackend) {
        MessageBoxW(
            nullptr,
            (L"Failed to load system d3d9.dll from " + std::wstring(wszRealModulePath)).c_str(),
            L"RE6 Crash Fix",
            MB_ICONERROR
        );
        ExitProcess(EXIT_FAILURE);
    }

    if (!InitOnceExecuteOnce(
        &g_ProxyInitOnce,
        ProxyInitOnceCallback,
        g_hTargetBackend,
        NULL
    )) {
        MessageBoxW(
            nullptr,
            L"Failed to initialize nameless ordinals of target d3d9.dll",
            L"RE6 Crash Fix",
            MB_ICONERROR
        );
        ExitProcess(EXIT_FAILURE);
    }

    return g_hTargetBackend;
}

FARPROC ResolveD3D9Proc(
    _In_ LPCSTR szProcName
) {
    HMODULE hTargetBackend = LoadD3D9();
    if (nullptr == hTargetBackend) {
        return nullptr;
    }

    FARPROC pfnProc = GetProcAddress(
        hTargetBackend,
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

