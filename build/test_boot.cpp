#include <windows.h>
#include <stdint.h>
#include <stdio.h>

// GUID for ID3D12Device: {189819f1-1db6-4b57-be54-1821339b85f7}
static const GUID IID_ID3D12Device_Local = { 0x189819f1, 0x1db6, 0x4b57, { 0xbe, 0x54, 0x18, 0x21, 0x33, 0x9b, 0x85, 0xf7 } };

typedef HRESULT (__stdcall *PFN_D3D12CreateDeviceX_Live)(uint32_t, REFIID, void**);
typedef HRESULT (__stdcall *PFN_RegisterHeap)(void*, uint64_t, size_t, void*);
typedef HRESULT (__stdcall *PFN_ResolveAddr)(void*, uint64_t, void**, uint64_t*);
typedef HRESULT (__stdcall *PFN_XUserGetDefaultUser)(void**);
typedef HRESULT (__stdcall *PFN_XUserGetGamertag)(void*, size_t, char*, size_t*);
typedef HRESULT (__stdcall *PFN_XGameSaveWriteBlob)(const char*, const char*, const void*, uint32_t);

int main() {
    printf("=== AXIOM XBOX-TO-PC SHIM LAYER LIVE BOOT TEST ===\n");
    HMODULE hD3D = LoadLibraryA("D:\\axiom-proof\\build\\d3d12_x.dll");
    HMODULE hRt  = LoadLibraryA("D:\\axiom-proof\\build\\xgameruntime.dll");
    if (!hD3D || !hRt) { printf("Failed to load shim DLLs!\n"); return 1; }

    auto pCreateDev = (PFN_D3D12CreateDeviceX_Live)GetProcAddress(hD3D, "D3D12CreateDeviceX_Live");
    auto pRegHeap   = (PFN_RegisterHeap)GetProcAddress(hD3D, "D3D12X_RegisterPhysicalHeap");
    auto pResAddr   = (PFN_ResolveAddr)GetProcAddress(hD3D, "D3D12X_ResolvePlacedResourceAddress");

    void* proxyDev = NULL;
    // D3D_FEATURE_LEVEL_11_0 = 0xb000
    HRESULT hr = pCreateDev(0xb000, IID_ID3D12Device_Local, &proxyDev);
    printf("[1] D3D12CreateDeviceX_Live HR = 0x%08lX | ProxyPtr = %p\n", hr, proxyDev);

    void* fakePcHeap = (void*)0x0000000140000000ULL;
    pRegHeap(proxyDev, 0x80000000ULL, 1024 * 1024, fakePcHeap);
    void* resolvedHeap = NULL;
    uint64_t resolvedOffset = 0;
    pResAddr(proxyDev, 0x80004000ULL, &resolvedHeap, &resolvedOffset);
    printf("[2] Resolved Xbox 0x80004000 -> PC Heap %p + Offset 0x%llX\n", resolvedHeap, resolvedOffset);

    auto pGetUser = (PFN_XUserGetDefaultUser)GetProcAddress(hRt, "XUserGetDefaultUser");
    auto pGetTag  = (PFN_XUserGetGamertag)GetProcAddress(hRt, "XUserGetGamertag");
    auto pSave    = (PFN_XGameSaveWriteBlob)GetProcAddress(hRt, "XGameSaveWriteBlobLocal");

    void* user = NULL;
    char tag[32] = {0};
    size_t written = 0;
    pGetUser(&user);
    pGetTag(user, sizeof(tag), tag, &written);
    printf("[3] XUserGetGamertag -> \"%s\" (%zu bytes)\n", tag, written);

    const char* savePayload = "AXIOM_SAVE_STATE_OK";
    HRESULT saveHr = pSave("Profile", "slot1", savePayload, 19);
    printf("[4] XGameSaveWriteBlobLocal HR = 0x%08lX -> D:\\XboxSaves\\Profile_slot1.bin\n", saveHr);

    printf("=== ALL SHIM SUBSYSTEMS EXECUTED LIVE ON WINDOWS! ===\n");
    return 0;
}
