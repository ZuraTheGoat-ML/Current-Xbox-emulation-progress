#include <windows.h>
#include <stdint.h>
#include <string.h>

static void PatchModuleIAT(HMODULE hTarget, const char* targetDll, const char* funcName, FARPROC newFunc) {
    if (!hTarget || !newFunc) return;
    HMODULE hOrigMod = LoadLibraryA(targetDll);
    ULONGLONG origAddr = hOrigMod ? (ULONGLONG)GetProcAddress(hOrigMod, funcName) : 0;

    uint8_t* base = (uint8_t*)hTarget;
    auto* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    auto* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    auto& impDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!impDir.VirtualAddress) return;

    auto* imp = (IMAGE_IMPORT_DESCRIPTOR*)(base + impDir.VirtualAddress);
    for (; imp->Name; ++imp) {
        const char* dll = (const char*)(base + imp->Name);
        if (_stricmp(dll, targetDll) != 0) continue;

        auto* firstThunk = (IMAGE_THUNK_DATA64*)(base + imp->FirstThunk);
        for (; firstThunk->u1.Function; ++firstThunk) {
            if (origAddr && firstThunk->u1.Function == origAddr) {
                DWORD oldProt = 0;
                VirtualProtect(&firstThunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt);
                firstThunk->u1.Function = (ULONGLONG)newFunc;
                VirtualProtect(&firstThunk->u1.Function, sizeof(void*), oldProt, &oldProt);
            }
        }
    }
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        HMODULE hExe   = GetModuleHandleA(NULL);
        HMODULE hD3D   = GetModuleHandleA("d3d12_x.dll");
        HMODULE hWinRT = GetModuleHandleA("winrt_input_bridge.dll");
        if (hD3D) {
            PatchModuleIAT(hExe, "d3d12.dll", "D3D12CreateDevice", GetProcAddress(hD3D, "D3D12CreateDevice"));
            PatchModuleIAT(hExe, "dxgi.dll",  "CreateDXGIFactory2", GetProcAddress(hD3D, "CreateDXGIFactory2"));
        }
        if (hWinRT) {
            PatchModuleIAT(hExe, "combase.dll", "RoGetActivationFactory", GetProcAddress(hWinRT, "RoGetActivationFactory_Hook"));
        }
    }
    return TRUE;
}

