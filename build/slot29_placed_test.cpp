#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);

int main() {
    ID3D12Device* devProxy = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&devProxy));
    ID3D12Device* realDev = *(ID3D12Device**)((uint8_t*)devProxy + 8);

    D3D12_HEAP_DESC hd = { 1024 * 1024, { D3D12_HEAP_TYPE_DEFAULT }, 0, D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS };
    ID3D12Heap* heap = nullptr;
    realDev->CreateHeap(&hd, IID_PPV_ARGS(&heap));

    // Standard C++ COM Vtable Slot 29 call with Xbox-tainted resource flags (0x80000000) & state (0x80000000)!
    D3D12_RESOURCE_DESC xboxBuf = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 65536, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, (D3D12_TEXTURE_LAYOUT)0x104, (D3D12_RESOURCE_FLAGS)0x80000000 };
    ID3D12Resource* placedRes = nullptr;
    HRESULT hr = devProxy->CreatePlacedResource(heap, 65536, &xboxBuf, (D3D12_RESOURCE_STATES)0x80000000, nullptr, IID_PPV_ARGS(&placedRes));
    printf("[1] Standard ID3D12Device::CreatePlacedResource (Vtable Slot 29 Hook) HR=0x%08lX | PlacedVRAM=%p\n", hr, placedRes);

    if (placedRes) placedRes->Release();
    if (heap) heap->Release();
    return 0;
}
