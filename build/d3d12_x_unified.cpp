#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define VTABLE_SLOT_COUNT 96
#define MAX_MAPPED_HEAPS 256

typedef uint64_t D3D12_GPU_VIRTUAL_ADDRESS;
typedef uint64_t D3D12XBOX_FRAME_PIPELINE_TOKEN;
typedef HRESULT (__stdcall *PFN_D3D12CreateDevice)(IUnknown* pAdapter, uint32_t MinFeatureLevel, REFIID riid, void** ppDevice);

typedef struct HeapMapping {
    D3D12_GPU_VIRTUAL_ADDRESS xboxBaseAddr;
    size_t sizeBytes;
    void* pcD3D12Heap;
    bool active;
} HeapMapping;

typedef struct ComProxyDevice {
    void** lpVtbl;
    void* realPcDevice;
    void* customVtable[VTABLE_SLOT_COUNT];
    HeapMapping heapTable[MAX_MAPPED_HEAPS];
    uint64_t currentFrameToken;
    HANDLE framePacingEvent;
} ComProxyDevice;

static void LogShim(const char* msg) {
    FILE* f = fopen("D:\\axiom_shim.log", "a");
    if (f) { fprintf(f, "[d3d12_x.dll] %s\n", msg); fclose(f); }
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t minFeatureLevel, REFIID riid, void** ppDevice) {
    if (!ppDevice) return E_INVALIDARG;
    HMODULE hD3D12 = LoadLibraryA("d3d12.dll");
    if (!hD3D12) return E_FAIL;
    auto fnCreate = (PFN_D3D12CreateDevice)GetProcAddress(hD3D12, "D3D12CreateDevice");
    if (!fnCreate) return E_FAIL;

    void* realDev = NULL;
    HRESULT hr = fnCreate(NULL, minFeatureLevel, riid, &realDev);
    if (FAILED(hr) || !realDev) return hr;

    ComProxyDevice* proxy = (ComProxyDevice*)malloc(sizeof(ComProxyDevice));
    if (!proxy) return E_OUTOFMEMORY;
    memset(proxy, 0, sizeof(ComProxyDevice));

    void** origVtbl = *(void***)realDev;
    memcpy(proxy->customVtable, origVtbl, VTABLE_SLOT_COUNT * sizeof(void*));
    proxy->lpVtbl = proxy->customVtable;
    proxy->realPcDevice = realDev;
    proxy->currentFrameToken = 1;
    proxy->framePacingEvent = CreateEventA(NULL, FALSE, TRUE, NULL);

    *ppDevice = proxy;
    LogShim("D3D12CreateDeviceX_Live -> Wrapped real PC ID3D12Device COM vtable!");
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_RegisterPhysicalHeap(ComProxyDevice* dev, D3D12_GPU_VIRTUAL_ADDRESS baseAddr, size_t sizeBytes, void* pcHeap) {
    if (!dev || !pcHeap || sizeBytes == 0) return E_INVALIDARG;
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        if (!dev->heapTable[i].active) {
            dev->heapTable[i] = { baseAddr, sizeBytes, pcHeap, true };
            LogShim("D3D12X_RegisterPhysicalHeap -> Mapped Xbox virtual range to PC heap slot");
            return S_OK;
        }
    }
    return E_OUTOFMEMORY;
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_ResolvePlacedResourceAddress(ComProxyDevice* dev, D3D12_GPU_VIRTUAL_ADDRESS xboxAddr, void** outPcHeap, uint64_t* outOffset) {
    if (!dev || !outPcHeap || !outOffset) return E_INVALIDARG;
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        HeapMapping& m = dev->heapTable[i];
        if (m.active && xboxAddr >= m.xboxBaseAddr && xboxAddr < m.xboxBaseAddr + m.sizeBytes) {
            *outPcHeap = m.pcD3D12Heap;
            *outOffset = xboxAddr - m.xboxBaseAddr;
            LogShim("D3D12X_ResolvePlacedResourceAddress -> Resolved Xbox addr to PC heap + offset");
            return S_OK;
        }
    }
    return E_INVALIDARG;
}
