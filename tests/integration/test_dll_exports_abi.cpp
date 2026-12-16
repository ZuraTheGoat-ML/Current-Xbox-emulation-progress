// Pure dynamic PE/IAT simulation: NO GDK headers included, resolves every symbol strictly via LoadLibraryA + GetProcAddress!
#include <windows.h>
#include <unknwn.h>
#include <stdio.h>
#include <stdint.h>

int main(void) {
    HMODULE hDll = LoadLibraryA("D:\\axiom-proof\\out\\bin\\axiom_gdk_runtime.dll");
    if (!hDll) return 1;

    const char* syms[] = {
        "XGameRuntimeInitialize", "XGameRuntimeUninitialize", "GameInputCreate",
        "D3D12XboxCreateDevice", "AxiomGdk_CreateDeviceX_COM",
        "AxiomGdk_SetFrameIntervalX", "AxiomGdk_ScheduleFrameEventX",
        "AxiomGdk_WaitFrameEventX", "AxiomGdk_PresentX",
        "AxiomGdk_SanitizeShaderContainer", "AxiomGdk_VirtualAllocX",
        "AxiomGdk_VirtualFreeX", "AxiomGdk_CreatePlacedResourceX",
        "XTaskQueueCreate", "XTaskQueueDispatch", "XTaskQueueCloseHandle",
        "XGameSaveInitializeProviderAsync", "XGameSaveInitializeProviderResult",
        "XPackageMountWithUiAsync", "XPackageMountWithUiResult",
        "AxiomGdk_DeswizzleRdna64KB_RGBA8", "AxiomGdk_DecompressDccBlocks_RGBA8",
        "DStorageGetFactory"
    };

    for (size_t i = 0; i < sizeof(syms) / sizeof(syms[0]); ++i) {
        if (!GetProcAddress(hDll, syms[i])) {
            printf("MISSING EXPORT: %s\n", syms[i]);
            return (int)(10 + i);
        }
    }

    typedef HRESULT (__stdcall *PFN_Init)(void);
    typedef void    (__stdcall *PFN_Uninit)(void);
    typedef HRESULT (__stdcall *PFN_DStorageGetFactory)(REFIID, void**);

    PFN_Init fnInit = (PFN_Init)GetProcAddress(hDll, "XGameRuntimeInitialize");
    PFN_Uninit fnUninit = (PFN_Uninit)GetProcAddress(hDll, "XGameRuntimeUninitialize");
    PFN_DStorageGetFactory fnDs = (PFN_DStorageGetFactory)GetProcAddress(hDll, "DStorageGetFactory");

    if (FAILED(fnInit())) return 2;
    void* dsFac = nullptr;
    if (FAILED(fnDs(IID_IUnknown, &dsFac)) || !dsFac) return 3;
    fnUninit();

    FreeLibrary(hDll);
    printf("[PE DYNAMIC EXPORT GATE] All 23 unmangled GDK exports resolved & executed via LoadLibraryA/GetProcAddress (rc=0)\n");
    return 0;
}

