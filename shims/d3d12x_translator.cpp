#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// AXIOM-1.3B D3D12_X -> Standard PC D3D12 GPU Translation Layer (d3d12_x.dll)
// ============================================================================

#define MAX_MAPPED_HEAPS 256
#define D3D12XBOX_FRAME_TOKEN_INVALID 0ULL

typedef uint64_t D3D12_GPU_VIRTUAL_ADDRESS;
typedef uint64_t D3D12XBOX_FRAME_PIPELINE_TOKEN;

typedef struct HeapMapping {
    D3D12_GPU_VIRTUAL_ADDRESS xboxBaseAddr;
    size_t sizeBytes;
    void* pcD3D12Heap;
    bool active;
} HeapMapping;

typedef struct WrappedD3D12Device {
    void* realPcDevice;
    HeapMapping heapTable[MAX_MAPPED_HEAPS];
    uint64_t currentFrameToken;
    HANDLE framePacingEvent;
} WrappedD3D12Device;

typedef struct WrappedCommandList {
    void* realPcCmdList;
    WrappedD3D12Device* parentDevice;
    uint32_t recordedDrawCalls;
    bool isRecording;
} WrappedCommandList;

// --- 1. D3D12CreateDeviceX: Strip Xbox-only flags, wrap real PC D3D12 device, and init frame pacing event ---
// Step 1: If !ppDevice return E_INVALIDARG
// Step 2: Allocate WrappedD3D12Device via malloc, return E_OUTOFMEMORY if null, zero-init with memset
// Step 3: Set currentFrameToken = 1, framePacingEvent = CreateEvent(NULL, FALSE, TRUE, NULL), store *ppDevice = dev and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12CreateDeviceX(void* pAdapter, uint32_t minimumFeatureLevel, uint32_t xboxFlags, void** ppDevice) {
    if (!ppDevice) return E_INVALIDARG;
    WrappedD3D12Device* dev = (WrappedD3D12Device*)malloc(sizeof(WrappedD3D12Device));
    if (!dev) return E_OUTOFMEMORY;
    memset(dev, 0, sizeof(*dev));
    
    *ppDevice = dev;
    dev->currentFrameToken = 1;
    dev->framePacingEvent = CreateEvent(NULL, FALSE, TRUE, NULL);
    return S_OK;
}

// --- 2. D3D12X_RegisterPhysicalHeap: Map Xbox raw GPU virtual address range to a PC ID3D12Heap slot ---
// Step 1: If !dev || !pcHeap || sizeBytes == 0 return E_INVALIDARG
// Step 2: Scan dev->heapTable[0..MAX_MAPPED_HEAPS-1] for first slot where !active
// Step 3: Populate xboxBaseAddr, sizeBytes, pcD3D12Heap, set active = true and return S_OK (or E_OUTOFMEMORY if full)
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_RegisterPhysicalHeap(WrappedD3D12Device* dev, D3D12_GPU_VIRTUAL_ADDRESS baseAddr, size_t sizeBytes, void* pcHeap) {
    if (!dev || !pcHeap || sizeBytes == 0) return E_INVALIDARG;
    
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        HeapMapping& mapping = dev->heapTable[i];
        
        if (!mapping.active) {
            mapping.xboxBaseAddr = baseAddr;
            mapping.sizeBytes = sizeBytes;
            mapping.pcD3D12Heap = pcHeap;
            mapping.active = true;
            
            return S_OK;
        }
    }
    
    return E_OUTOFMEMORY;
}

// --- 3. D3D12X_ResolvePlacedResourceAddress: Translate Xbox GPU virtual address -> PC ID3D12Heap + byte offset ---
// Step 1: If !dev || !outPcHeap || !outHeapOffset return E_INVALIDARG
// Step 2: Loop over dev->heapTable; if active and xboxAddr >= xboxBaseAddr and xboxAddr < xboxBaseAddr + sizeBytes, compute *outHeapOffset = xboxAddr - xboxBaseAddr and *outPcHeap = pcD3D12Heap and return S_OK
// Step 3: Return E_INVALIDARG if no matching heap range is found
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_ResolvePlacedResourceAddress(WrappedD3D12Device* dev, D3D12_GPU_VIRTUAL_ADDRESS xboxAddr, void** outPcHeap, uint64_t* outHeapOffset) {
    if (!dev || !outPcHeap || !outHeapOffset) return E_INVALIDARG;
    
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        HeapMapping& mapping = dev->heapTable[i];
        
        if (!mapping.active || xboxAddr < mapping.xboxBaseAddr || xboxAddr >= mapping.xboxBaseAddr + mapping.sizeBytes) continue;
        
        *outPcHeap = mapping.pcD3D12Heap;
        *outHeapOffset = (uint64_t)(xboxAddr - mapping.xboxBaseAddr);
        return S_OK;
    }
    
    return E_INVALIDARG;
}

// --- 4. D3D12X_WaitFrameEventX: Translate Xbox VBlank frame pipeline token into Win32 wait pacing ---
// Step 1: If !dev return E_INVALIDARG
// Step 2: Wait on dev->framePacingEvent with WaitForSingleObject(dev->framePacingEvent, timeoutMs)
// Step 3: Increment dev->currentFrameToken, store into *outNewToken if non-null, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_WaitFrameEventX(WrappedD3D12Device* dev, uint32_t timeoutMs, D3D12XBOX_FRAME_PIPELINE_TOKEN* outNewToken) {
    if (!dev || !outNewToken) return E_INVALIDARG;
    
    WaitForSingleObject(dev->framePacingEvent, timeoutMs);
    ++dev->currentFrameToken;
    *outNewToken = dev->currentFrameToken;
    return S_OK;
}

// --- 5. D3D12X_DrawIndexedInstancedShim: Validate command list recording state and translate draw call ---
// Step 1: If !cmdList || !cmdList->isRecording || indexCountPerInstance == 0 return E_INVALIDARG
// Step 2: Increment cmdList->recordedDrawCalls
// Step 3: Return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_DrawIndexedInstancedShim(WrappedCommandList* cmdList, uint32_t indexCountPerInstance, uint32_t instanceCount, uint32_t startIndexLocation, int32_t baseVertexLocation, uint32_t startInstanceLocation) {
    if (!cmdList || !cmdList->isRecording || indexCountPerInstance == 0) return E_INVALIDARG;
    
    ++cmdList->recordedDrawCalls;
    return S_OK;
}

