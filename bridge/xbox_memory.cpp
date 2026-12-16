#include "gamecore.h"
#include "d3d12_xs.h"
#include <string.h>

void* AXIOM_GDK_CALL AxiomGdk_VirtualAllocX(void* lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect) {
    if (dwSize == 0) return nullptr;
    SIZE_T aligned = (dwSize + 0xFFFFULL) & ~0xFFFFULL; // 64KB Xbox / D3D12 placement alignment
    return VirtualAlloc(lpAddress, aligned, flAllocationType, flProtect);
}

BOOL AXIOM_GDK_CALL AxiomGdk_VirtualFreeX(void* lpAddress, SIZE_T dwSize, DWORD dwFreeType) {
    if (!lpAddress) return FALSE;
    return VirtualFree(lpAddress, (dwFreeType & MEM_RELEASE) ? 0 : dwSize, dwFreeType);
}

HRESULT AXIOM_GDK_CALL AxiomGdk_CreatePlacedResourceX(
    ID3D12Device* dev,
    D3D12_GPU_VIRTUAL_ADDRESS gpuVirtualAddress,
    const D3D12_RESOURCE_DESC* pDesc,
    D3D12_RESOURCE_STATES initialState,
    const D3D12_CLEAR_VALUE* pOptimizedClearValue,
    REFIID riid,
    void** ppvResource)
{
    if (!dev || !pDesc || !ppvResource) return E_INVALIDARG;
    *ppvResource = nullptr;

    D3D12_RESOURCE_ALLOCATION_INFO info = {};
    dev->GetResourceAllocationInfo(&info, 0, 1, pDesc);
    UINT64 heapBytes = (info.SizeInBytes + 0xFFFFULL) & ~0xFFFFULL;
    if (heapBytes == 0) heapBytes = 0x10000ULL;

    bool isUpload = (pDesc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) && (initialState == D3D12_RESOURCE_STATE_GENERIC_READ);
    D3D12_HEAP_DESC hd = {};
    hd.SizeInBytes = heapBytes;
    hd.Properties.Type = isUpload ? D3D12_HEAP_TYPE_UPLOAD : D3D12_HEAP_TYPE_DEFAULT;
    hd.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    hd.Flags = (pDesc->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER)
        ? D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS
        : ((pDesc->Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL))
            ? D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES
            : D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES);

    ID3D12Heap* heap = nullptr;
    HRESULT hr = dev->CreateHeap(&hd, IID_PPV_ARGS(&heap));
    if (FAILED(hr) || !heap) return hr;

    ID3D12Resource* res = nullptr;
    hr = dev->CreatePlacedResource(heap, 0, pDesc, initialState, pOptimizedClearValue, IID_PPV_ARGS(&res));
    heap->Release();
    if (FAILED(hr) || !res) return hr;

    // If caller pre-populated a valid CPU buffer at gpuVirtualAddress, mirror initial bytes into the placed upload buffer
    if (isUpload && gpuVirtualAddress != 0 && pDesc->Width > 0) {
        void* mapped = nullptr;
        if (SUCCEEDED(res->Map(0, nullptr, &mapped)) && mapped) {
            memcpy(mapped, (const void*)(uintptr_t)gpuVirtualAddress, (size_t)pDesc->Width);
            res->Unmap(0, nullptr);
        }
    }

    hr = res->QueryInterface(riid, ppvResource);
    res->Release();
    return hr;
}
