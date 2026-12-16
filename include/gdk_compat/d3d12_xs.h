#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - Xbox Series X|S (Scarlett) Header Boundary
#include "d3d12_x.h"

struct D3D12XBOX_CREATE_DEVICE_PARAMETERS;

// [ABI-VERIFIED] Entry point observed in Microsoft Xbox-GDK-Samples (SimpleTriangle/DeviceResources.cpp)
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL D3D12XboxCreateDevice(
    IUnknown* pAdapter,
    const D3D12XBOX_CREATE_DEVICE_PARAMETERS* pParams,
    REFIID riid,
    void** ppDevice
);

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_CreateDeviceX_COM(IAxiomD3D12DeviceX** ppDevice);

// [COMPAT-BRIDGE] Strips Xbox RTS0/vendor chunks from DXBC (SM5) and DXIL (SM6.x) containers and re-signs digest.
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_SanitizeShaderContainer(const void* srcBytecode, SIZE_T srcSize, void** outBytecode, SIZE_T* outSize);

// [COMPAT-BRIDGE] Translates Xbox GPU virtual address placement onto PC ID3D12Heap + CreatePlacedResource
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_CreatePlacedResourceX(ID3D12Device* dev, D3D12_GPU_VIRTUAL_ADDRESS gpuVirtualAddress, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES initialState, const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riid, void** ppvResource);
