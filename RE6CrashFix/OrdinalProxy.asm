CPU 386
BITS 32

GLOBAL _ProxyOrdinal16
GLOBAL _ProxyOrdinal28257
GLOBAL _ProxyOrdinal28258

EXTERN _g_pfnOrdinal16
EXTERN _g_pfnOrdinal28257
EXTERN _g_pfnOrdinal28258

SECTION .text

_ProxyOrdinal16:
    JMP DWORD [_g_pfnOrdinal16]

_ProxyOrdinal28257:
    JMP DWORD [_g_pfnOrdinal28257]

_ProxyOrdinal28258:
    JMP DWORD [_g_pfnOrdinal28258]