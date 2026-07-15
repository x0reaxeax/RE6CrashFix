#ifndef _RE6_CRASHFIX_D3DEF_HPP
#define _RE6_CRASHFIX_D3DEF_HPP

#include <d3d9.h>

#define GLOBAL
#define MAYBE_UNUSED
#define STATIC static

#define MAX_PATH_ON_DRUGS (MAX_PATH * 4)

typedef IDirect3D9* (WINAPI* PFN_Direct3DCreate9)(
    UINT SDKVersion
);

typedef UINT(STDMETHODCALLTYPE* PFN_GetAdapterModeCount)(
    IDirect3D9* This,
    UINT Adapter,
    D3DFORMAT Format
);

typedef HRESULT(STDMETHODCALLTYPE* PFN_EnumAdapterModes)(
    IDirect3D9* This,
    UINT Adapter,
    D3DFORMAT Format,
    UINT Mode,
    D3DDISPLAYMODE* pMode
);

constexpr DWORD IDX_GetAdapterModeCount = 6;
constexpr DWORD IDX_EnumAdapterModes = 7;

#endif // _RE6_CRASHFIX_D3DEF_HPP