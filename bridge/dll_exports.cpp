#include "XGameRuntimeInit.h"
#include "GameInput.h"
#include "XGameSave.h"
#include "XPackage.h"
#include "d3d12_xs.h"
#include "winrt_x.h"
#include "xsystem_xmem.h"
#include "dstorage_x.h"
#include "xg_rdna.h"

// Force linker to pull all bridge objects from libaxiom_gdk_bridge.a and export their C symbols cleanly
extern "C" __declspec(dllexport) void* __stdcall AxiomGdk_QueryExportTable(void) {
    static void* kExports[] = {
        (void*)&XGameRuntimeInitialize,
        (void*)&XGameRuntimeUninitialize,
        (void*)&GameInputCreate,
        (void*)&D3D12XboxCreateDevice,
        (void*)&AxiomGdk_CreateDeviceX_COM,
        (void*)&AxiomGdk_SetFrameIntervalX,
        (void*)&AxiomGdk_ScheduleFrameEventX,
        (void*)&AxiomGdk_WaitFrameEventX,
        (void*)&AxiomGdk_PresentX,
        (void*)&AxiomGdk_SanitizeShaderContainer,
        (void*)&AxiomGdk_VirtualAllocX,
        (void*)&AxiomGdk_VirtualFreeX,
        (void*)&AxiomGdk_CreatePlacedResourceX,
        (void*)&XTaskQueueCreate,
        (void*)&XTaskQueueCloseHandle,
        (void*)&XTaskQueueDispatch,
        (void*)&XGameSaveInitializeProviderAsync,
        (void*)&XGameSaveInitializeProviderResult,
        (void*)&XGameSaveCloseProvider,
        (void*)&XGameSaveCreateContainer,
        (void*)&XGameSaveCloseContainer,
        (void*)&XGameSaveCreateUpdate,
        (void*)&XGameSaveSubmitBlobWrite,
        (void*)&XGameSaveSubmitUpdateAsync,
        (void*)&XGameSaveSubmitUpdateResult,
        (void*)&XGameSaveCloseUpdate,
        (void*)&XGameSaveReadBlobDataAsync,
        (void*)&XGameSaveReadBlobDataResult,
        (void*)&AxiomGdk_DeswizzleRdna64KB_RGBA8,
        (void*)&AxiomGdk_DecompressDccBlocks_RGBA8,
        (void*)&XPackageMountWithUiAsync,
        (void*)&XPackageMountWithUiResult,
        (void*)&XPackageGetMountPathSize,
        (void*)&XPackageGetMountPath,
        (void*)&XPackageCloseMountHandle,
        (void*)&XPackageFindChunkAvailability,
        (void*)&XPackageEnumeratePackages,
        (void*)&DStorageGetFactory,
        (void*)&AxiomGdk_RoGetActivationFactory
    };
    return kExports;
}

extern "C" __declspec(dllexport) HRESULT __stdcall AxiomGdk_UnimplementedStub(void) { return E_NOTIMPL; }

extern "C" HRESULT __stdcall D3D12CreateDevice(IUnknown* pAdapter, D3D_FEATURE_LEVEL minLvl, REFIID riid, void** ppDevice) { (void)pAdapter; (void)minLvl; (void)riid; return AxiomGdk_CreateDeviceX_COM((IAxiomD3D12DeviceX**)ppDevice); }




extern "C" HRESULT __stdcall Axiom_ForwardSerializeRootSignature(const D3D12_ROOT_SIGNATURE_DESC* d, D3D_ROOT_SIGNATURE_VERSION v, ID3DBlob** b, ID3DBlob** e) { return D3D12SerializeRootSignature(d, v, b, e); }



extern "C" void* AxiomGdk_KeepPoolExports(void) { static void* p[] = { (void*)&XTaskQueueSubmitCallback, (void*)&XTaskQueueSubmitDelayedCallback }; return p; }

extern "C" void* AxiomGdk_KeepXMemExports(void) { static void* p[] = { (void*)&XSystemGetDeviceType, (void*)&XSystemGetAnalyticsInfo, (void*)&XMemAlloc, (void*)&XMemFree, (void*)&XMemAllocDefault, (void*)&XMemFreeDefault }; return p; }

#include "xbox_vfs.h"
static void PatchHostCreateFileWIAT(void) {
    uint8_t* base = (uint8_t*)GetModuleHandleA(NULL);
    if (!base) return;
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    DWORD impRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!impRva) return;
    for (IMAGE_IMPORT_DESCRIPTOR* d = (IMAGE_IMPORT_DESCRIPTOR*)(base + impRva); d->Name; ++d) {
        if (_stricmp((const char*)(base + d->Name), "kernel32.dll") == 0) {
            IMAGE_THUNK_DATA64* orig = (IMAGE_THUNK_DATA64*)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
            IMAGE_THUNK_DATA64* iat  = (IMAGE_THUNK_DATA64*)(base + d->FirstThunk);
            for (; orig->u1.AddressOfData; ++orig, ++iat) {
                if ((orig->u1.Ordinal & IMAGE_ORDINAL_FLAG64) == 0) {
                    const char* fn = (const char*)(base + orig->u1.AddressOfData + 2);
                    if (strcmp(fn, "CreateFileW") == 0) {
                        DWORD oldP = 0;
                        VirtualProtect(&iat->u1.Function, 8, PAGE_READWRITE, &oldP);
                        iat->u1.Function = (ULONGLONG)(uintptr_t)&AxiomGdk_CreateFileW;
                        VirtualProtect(&iat->u1.Function, 8, oldP, &oldP);
                    }
                }
            }
        }
    }
}
extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) PatchHostCreateFileWIAT();
    return TRUE;
}
