#pragma once
#include "gamecore.h"

struct AXIOM_GAME_CONFIG {
    char titleId[64];
    char executableName[MAX_PATH];
    char packageRoot[MAX_PATH];
};

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_MountGameRoot(const wchar_t* packageRootDir);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_ParseGameConfig(const char* configPath, AXIOM_GAME_CONFIG* outCfg);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_ResolveXboxPathW(const wchar_t* xboxPath, wchar_t* outHostPath, size_t maxChars);
AXIOM_GDK_API HANDLE  AXIOM_GDK_CALL AxiomGdk_CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
