#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - Core Macros & Calling Conventions
// Status: Header-only foundation (no speculative Xbox ABI structs defined).
#include <windows.h>
#include <stdint.h>

#define AXIOM_GDK_CALL __stdcall
#ifdef AXIOM_GDK_BUILD_DLL
  #define AXIOM_GDK_API extern "C" __declspec(dllexport)
#else
  #define AXIOM_GDK_API extern "C"
#endif
