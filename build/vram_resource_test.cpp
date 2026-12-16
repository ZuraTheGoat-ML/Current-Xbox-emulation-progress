#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_RegisterPhysicalHeap(void*, uint64_t, size_t, void*);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreateCommittedResourceX(void*, const D3D12_HEAP_PROPERTIES*, D3D12_HEAP_FLAGS, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreatePlacedResourceX(void*, uint64_t, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**);

int main() {
    void* devProxy = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS((ID3D12Device**)&devProxy));
    ID3D12Device* realDev = *(ID3D12Device**)((uint8_t*)devProxy + 8);

    // 1. Test Xbox-flagged 1920x1080 Texture2D sanitization & real VRAM allocation
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC xboxTexDesc = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 1920, 1080, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, (D3D12_TEXTURE_LAYOUT)0x104, (D3D12_RESOURCE_FLAGS)0x80000001 };
    ID3D12Resource* tex2D = nullptr;
    HRESULT hr1 = D3D12X_CreateCommittedResourceX(devProxy, &hp, (D3D12_HEAP_FLAGS)0x80000000, &xboxTexDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&tex2D));
    printf("[1] D3D12X_CreateCommittedResourceX (1080p Xbox-flagged Texture2D) HR=0x%08lX | VRAM Ptr=%p\n", hr1, tex2D);

    // 2. Test Xbox physical address -> real PC ID3D12Heap -> CreatePlacedResourceX
    D3D12_HEAP_DESC hd = { 1024 * 1024, { D3D12_HEAP_TYPE_DEFAULT }, 0, D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS };
    ID3D12Heap* realHeap = nullptr;
    realDev->CreateHeap(&hd, IID_PPV_ARGS(&realHeap));
    D3D12X_RegisterPhysicalHeap(devProxy, 0x90000000ULL, 1024 * 1024, realHeap);

    D3D12_RESOURCE_DESC placedBufDesc = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 65536, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* placedBuf = nullptr;
    HRESULT hr2 = D3D12X_CreatePlacedResourceX(devProxy, 0x90010000ULL, &placedBufDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&placedBuf));
    printf("[2] D3D12X_CreatePlacedResourceX (Xbox Addr 0x90010000 -> Heap Offset 64KB) HR=0x%08lX | Buffer Ptr=%p\n", hr2, placedBuf);

    if (placedBuf) placedBuf->Release();
    if (realHeap) realHeap->Release();
    if (tex2D) tex2D->Release();
    return 0;
}
