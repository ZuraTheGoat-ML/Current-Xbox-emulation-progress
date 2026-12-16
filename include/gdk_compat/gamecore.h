#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - Core Macros & Calling Conventions
// Status: Header-only foundation (no speculative Xbox ABI structs defined).
#include <windows.h>
#include <stdint.h>

#define AXIOM_GDK_CALL __stdcall
#ifdef AXIOM_GDK_BUILD_DLL
  #ifdef AXIOM_GDK_EXPORTS
#define AXIOM_GDK_API extern "C" __declspec(dllexport)
#else
#define AXIOM_GDK_API extern "C"
#endif __declspec(dllexport)
#else
  #ifdef AXIOM_GDK_EXPORTS
#define AXIOM_GDK_API extern "C" __declspec(dllexport)
#else
#define AXIOM_GDK_API extern "C"
#endif
#endif

// [COMPAT-BRIDGE] 64KB-aligned Xbox virtual memory helpers
AXIOM_GDK_API void* AXIOM_GDK_CALL AxiomGdk_VirtualAllocX(void* lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
AXIOM_GDK_API BOOL  AXIOM_GDK_CALL AxiomGdk_VirtualFreeX(void* lpAddress, SIZE_T dwSize, DWORD dwFreeType);

