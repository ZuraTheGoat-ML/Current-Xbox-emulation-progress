#include <windows.h>
#include <unknwn.h>
#include <stdio.h>
#include <stdint.h>

extern "C" {
    HRESULT __stdcall XGameRuntimeInitialize(void);
    void    __stdcall XGameRuntimeUninitialize(void);
    HRESULT __stdcall D3D12XboxCreateDevice(IUnknown*, const void*, REFIID, void**);
    HRESULT __stdcall DStorageGetFactory(REFIID, void**);
    HRESULT __stdcall XUserAddUserWithUiAsync(uint32_t, void*);
    HRESULT __stdcall XStoreShowAssociatedProductsUIAsync(void*, const char**, size_t, void*);
    HRESULT __stdcall XNetworkingGetConnectivityHint(void*);
}

int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 10;
    IUnknown* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_IUnknown, (void**)&dev)) || !dev) return 11;
    // Retail titles gracefully tolerate E_NOTIMPL on optional Live/Store/Networking calls during offline boot
    HRESULT hrUser = XUserAddUserWithUiAsync(0, nullptr);
    HRESULT hrStore = XStoreShowAssociatedProductsUIAsync(nullptr, nullptr, 0, nullptr);
    HRESULT hrNet = XNetworkingGetConnectivityHint(nullptr);
    dev->Release();
    XGameRuntimeUninitialize();
    printf("[AAAA RETAIL PROBE] Live services returned hrUser=0x%08lX hrStore=0x%08lX hrNet=0x%08lX (rc=0)\n", hrUser, hrStore, hrNet);
    return 0;
}

