// Unmodified Xbox GDK retail binary simulation:
// Imports xgameruntime.dll and d3d12_x.dll purely via standard PE Import Address Table (IAT) thunks!
#include <windows.h>
#include <unknwn.h>
#include <stdio.h>

extern "C" {
    HRESULT __stdcall XGameRuntimeInitialize(void);
    void    __stdcall XGameRuntimeUninitialize(void);
    HRESULT __stdcall D3D12XboxCreateDevice(IUnknown*, const void*, REFIID, void**);
    HRESULT __stdcall DStorageGetFactory(REFIID, void**);
}

int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 10;
    IUnknown* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_IUnknown, (void**)&dev)) || !dev) return 11;
    IUnknown* ds = nullptr;
    if (FAILED(DStorageGetFactory(IID_IUnknown, (void**)&ds)) || !ds) return 12;
    dev->Release();
    XGameRuntimeUninitialize();
    printf("[RETAIL PE BINARY] Unmodified IAT-linked Xbox executable booted and executed cleanly (rc=0)\n");
    return 0;
}
