#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// AXIOM-1.3B D3D12_X Binary COM Vtable Proxy & Real PC D3D12 Pass-Through
// ============================================================================

#define VTABLE_SLOT_COUNT 96
#define SLOT_CREATE_PLACED_RESOURCE_X 29
#define SLOT_WAIT_FRAME_EVENT_X 48

typedef HRESULT (__stdcall *PFN_D3D12CreateDevice)(IUnknown* pAdapter, uint32_t MinFeatureLevel, REFIID riid, void** ppDevice);

typedef struct ComProxyObject {
    void** lpVtbl;              // Binary COM vtable pointer (must be offset 0!)
    void* realPcComObject;      // Underlying PC ID3D12Device* / ID3D12GraphicsCommandList*
    void* customVtable[VTABLE_SLOT_COUNT];
    uint64_t frameToken;
} ComProxyObject;

// --- 1. CreateComVtableProxy: Clone real PC COM object vtable into customVtable so 90% of calls pass straight through ---
// Step 1: If !realPcObj return NULL
// Step 2: Allocate ComProxyObject via malloc, return NULL if null, zero-init with memset
// Step 3: Read original vtable array from *(void***)realPcObj, memcpy(proxy->customVtable, originalVTable, VTABLE_SLOT_COUNT * sizeof(void*)), set proxy->lpVtbl = proxy->customVtable and proxy->realPcComObject = realPcObj, and return proxy
extern "C" __declspec(dllexport) ComProxyObject* __stdcall CreateComVtableProxy(void* realPcObj) {
    if (!realPcObj) return NULL;
    
    // Allocate ComProxyObject via malloc, return NULL if null, zero-init with memset
    auto proxy = (ComProxyObject*)malloc(sizeof(ComProxyObject));
    if (!proxy) return NULL;
    memset(proxy, 0, sizeof(ComProxyObject));
    
    // Read original vtable array from *(void***)realPcObj, memcpy(proxy->customVtable, originalVTable, VTABLE_SLOT_COUNT * sizeof(void*)), set proxy->lpVtbl = proxy->customVtable and proxy->realPcComObject = realPcObj, and return proxy
    auto* originalVTable = (void**)*(void***)(realPcObj);
    memcpy(proxy->customVtable, originalVTable, VTABLE_SLOT_COUNT * sizeof(void*));
    proxy->lpVtbl = proxy->customVtable;
    proxy->realPcComObject = realPcObj;
    
    return proxy;
}

// --- 2. PatchXboxVtableSlot: Override a single Xbox-exclusive COM vtable index with a custom PC translation trampoline ---
// Step 1: If !proxy || slotIndex >= VTABLE_SLOT_COUNT || !hookFn return E_INVALIDARG
// Step 2: Overwrite proxy->customVtable[slotIndex] = hookFn
// Step 3: Return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall PatchXboxVtableSlot(ComProxyObject* proxy, uint32_t slotIndex, void* hookFn) {
    if (!proxy || slotIndex >= VTABLE_SLOT_COUNT || !hookFn) return E_INVALIDARG;
    
    // Overwrite proxy->customVtable[slotIndex] = hookFn
    proxy->customVtable[slotIndex] = hookFn;
    
    return S_OK;
}

// --- 3. D3D12CreateDeviceX_LiveForwarder: Load System32 d3d12.dll, instantiate real PC ID3D12Device, and wrap in ComProxyObject ---
// Step 1: If !ppDevice return E_INVALIDARG
// Step 2: Call LoadLibraryA("d3d12.dll") and GetProcAddress for "D3D12CreateDevice"; return E_FAIL if null
// Step 3: Invoke D3D12CreateDevice(NULL, minimumFeatureLevel, riid, &realDev), wrap realDev with CreateComVtableProxy(realDev), assign *ppDevice and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12CreateDeviceX_LiveForwarder(uint32_t minimumFeatureLevel, REFIID riid, void** ppDevice) {
    if (!ppDevice) return E_INVALIDARG;
    
    // Call LoadLibraryA("d3d12.dll") and GetProcAddress for "D3D12CreateDevice"; return E_FAIL if null
    auto d3d12 = (PFN_D3D12CreateDevice)GetProcAddress(LoadLibraryA("d3d12.dll"), "D3D12CreateDevice");
    if (!d3d12) return E_FAIL;
    
    // Invoke D3D12CreateDevice(NULL, minimumFeatureLevel, riid, &realDev), wrap realDev with CreateComVtableProxy(realDev), assign *ppDevice and return S_OK
    void* realDev = NULL;
    auto hr = d3d12(NULL, minimumFeatureLevel, riid, &realDev);
    
        if (SUCCEEDED(hr) && realDev) {
        ComProxyObject* proxy = CreateComVtableProxy(realDev);
        if (!proxy) return E_OUTOFMEMORY;
        *ppDevice = (void*)proxy;
    } else {
        *ppDevice = NULL;
    }

    return hr;
}
