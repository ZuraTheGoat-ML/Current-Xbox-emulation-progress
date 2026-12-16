#include "XGameRuntimeInit.h"
#include "d3d12_xs.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    // 1. Negative contract checks
    if (AxiomGdk_VirtualAllocX(nullptr, 0, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE) != nullptr) return 1;
    if (AxiomGdk_CreatePlacedResourceX(nullptr, 0, nullptr, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_ID3D12Resource, nullptr) != E_INVALIDARG) return 2;

    if (FAILED(XGameRuntimeInitialize())) return 3;
    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&dev))) || !dev) return 4;

    // 2. Allocate 64KB-aligned Xbox virtual memory & stamp known payload
    void* xmem = AxiomGdk_VirtualAllocX(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!xmem || (((uintptr_t)xmem & 0xFFFFULL) != 0)) return 5;
    uint32_t* words = (uint32_t*)xmem;
    for (uint32_t i = 0; i < 64; ++i) words[i] = 0xA1000000u + i;

    // 3. Place a 256-byte GPU buffer directly over xmem via AxiomGdk_CreatePlacedResourceX
    D3D12_RESOURCE_DESC bufDesc = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 256, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* placedBuf = nullptr;
    if (FAILED(AxiomGdk_CreatePlacedResourceX(dev, (D3D12_GPU_VIRTUAL_ADDRESS)(uintptr_t)xmem, &bufDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&placedBuf))) || !placedBuf) return 6;
    if (placedBuf->GetGPUVirtualAddress() == 0) return 7;

    // Verify mirrored payload inside placed GPU buffer
    void* checkPtr = nullptr; placedBuf->Map(0, nullptr, &checkPtr);
    bool match = (memcmp(checkPtr, xmem, 256) == 0);
    placedBuf->Unmap(0, nullptr);
    if (!match) return 8;

    // 4. Place a 256x256 RGBA8 Texture2D via AxiomGdk_CreatePlacedResourceX
    D3D12_RESOURCE_DESC texDesc = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 256, 256, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* placedTex = nullptr;
    if (FAILED(AxiomGdk_CreatePlacedResourceX(dev, 0, &texDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&placedTex))) || !placedTex) return 9;

    placedTex->Release();
    placedBuf->Release();
    if (!AxiomGdk_VirtualFreeX(xmem, 0, MEM_RELEASE)) return 10;
    dev->Release();
    XGameRuntimeUninitialize();

    printf("[PHASE C PLACED RESOURCE GATE] VirtualAllocX (64KB aligned) + CreatePlacedResourceX (Buffer + 256x256 Tex2D) verified (rc=0)\n");
    return 0;
}
