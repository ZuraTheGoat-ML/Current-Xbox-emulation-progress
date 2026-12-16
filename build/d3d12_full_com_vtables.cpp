#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// AXIOM-1.3B Full 140-Slot DirectX 12 Binary COM Vtable Proxy Engine
// Covers ID3D12Device (44 slots) + ID3D12GraphicsCommandList (96 slots)
// ============================================================================

#define DEVICE_VTABLE_SLOTS 44
#define CMDLIST_VTABLE_SLOTS 96

typedef struct ComVtableProxy {
    void** lpVtbl;                     // Offset 0: Binary COM vtable pointer
    void* realPcComObject;             // Offset 8: Real PC ID3D12Device* / ID3D12GraphicsCommandList*
    void* vtable[CMDLIST_VTABLE_SLOTS]; // Full 1:1 binary vtable clone (up to 96 slots)
    uint32_t slotCount;
} ComVtableProxy;

typedef HRESULT (__stdcall *PFN_Dev_CreateCommandQueue)(ID3D12Device*, const D3D12_COMMAND_QUEUE_DESC*, REFIID, void**);
typedef HRESULT (__stdcall *PFN_Dev_CreateCommittedResource)(ID3D12Device*, const D3D12_HEAP_PROPERTIES*, D3D12_HEAP_FLAGS, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**);
typedef HRESULT (__stdcall *PFN_Cmd_Close)(ID3D12GraphicsCommandList*);
typedef void    (__stdcall *PFN_Cmd_ResourceBarrier)(ID3D12GraphicsCommandList*, UINT, const D3D12_RESOURCE_BARRIER*);
typedef void    (__stdcall *PFN_Cmd_DrawIndexedInstanced)(ID3D12GraphicsCommandList*, UINT, UINT, UINT, INT, UINT);

// --- 1. InitFullDeviceVtableProxy: Clone all 44 ID3D12Device COM vtable slots and bind custom Xbox->PC slot overrides ---
// Step 1: If !realPcDevice || !outProxy return E_INVALIDARG
// Step 2: Zero-init *outProxy via memset, set outProxy->realPcComObject = realPcDevice and outProxy->slotCount = DEVICE_VTABLE_SLOTS
// Step 3: Read void** srcVtbl = *(void***)realPcDevice, memcpy(outProxy->vtable, srcVtbl, DEVICE_VTABLE_SLOTS * sizeof(void*)), set outProxy->lpVtbl = outProxy->vtable, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall InitFullDeviceVtableProxy(ID3D12Device* realPcDevice, ComVtableProxy* outProxy) {
    if (!realPcDevice || !outProxy) return E_INVALIDARG;
    
    memset(outProxy, 0, sizeof(*outProxy));
    outProxy->realPcComObject = realPcDevice;
    outProxy->slotCount = DEVICE_VTABLE_SLOTS;
    
    void** srcVtbl = *(void***)realPcDevice;
    memcpy(outProxy->vtable, srcVtbl, CMDLIST_VTABLE_SLOTS * sizeof(void*));
    outProxy->lpVtbl = outProxy->vtable;
    
    return S_OK;
}

// --- 2. InitFullCmdListVtableProxy: Clone all 96 ID3D12GraphicsCommandList COM vtable slots for 1:1 ABI compatibility ---
// Step 1: If !realPcCmdList || !outProxy return E_INVALIDARG
// Step 2: Zero-init *outProxy via memset, set outProxy->realPcComObject = realPcCmdList and outProxy->slotCount = CMDLIST_VTABLE_SLOTS
// Step 3: Read void** srcVtbl = *(void***)realPcCmdList, memcpy(outProxy->vtable, srcVtbl, CMDLIST_VTABLE_SLOTS * sizeof(void*)), set outProxy->lpVtbl = outProxy->vtable, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall InitFullCmdListVtableProxy(ID3D12GraphicsCommandList* realPcCmdList, ComVtableProxy* outProxy) {
    if (!realPcCmdList || !outProxy) return E_INVALIDARG;
    
    memset(outProxy, 0, sizeof(*outProxy));
    outProxy->realPcComObject = realPcCmdList;
    outProxy->slotCount = CMDLIST_VTABLE_SLOTS;
    
    void** srcVtbl = *(void***)realPcCmdList;
    memcpy(outProxy->vtable, srcVtbl, CMDLIST_VTABLE_SLOTS * sizeof(void*));
    outProxy->lpVtbl = outProxy->vtable;
    
    return S_OK;
}

// --- 3. VtableSlot7_CreateCommandQueue: Unpack realPcComObject from ComVtableProxy and forward CreateCommandQueue to PC GPU ---
// Step 1: If !proxy || !proxy->realPcComObject || !desc || !ppCommandQueue return E_INVALIDARG
// Step 2: Read void** realVtbl = *(void***)proxy->realPcComObject and cast realVtbl[7] to PFN_Dev_CreateCommandQueue
// Step 3: Return fn((ID3D12Device*)proxy->realPcComObject, desc, riid, ppCommandQueue)
extern "C" __declspec(dllexport) HRESULT __stdcall VtableSlot7_CreateCommandQueue(ComVtableProxy* proxy, const D3D12_COMMAND_QUEUE_DESC* desc, REFIID riid, void** ppCommandQueue) {
    if (!proxy || !desc || !ppCommandQueue) return E_INVALIDARG;
    
    // Read realVtbl from ComVtableProxy and cast to PFN_Dev_CreateCommandQueue
    void** realVtbl = *(void***)proxy->realPcComObject;
    if (!realVtbl[7]) return E_INVALIDARG;
    
    // Forward CreateCommandQueue to PC GPU and return result
    PFN_Dev_CreateCommandQueue fn = (PFN_Dev_CreateCommandQueue)realVtbl[7];
    return fn((ID3D12Device*)proxy->realPcComObject, desc, riid, ppCommandQueue);
}

// --- 4. VtableSlot9_CmdListClose: Unpack realPcComObject and invoke ID3D12GraphicsCommandList::Close (slot 9) ---
// Step 1: If !proxy || !proxy->realPcComObject return E_INVALIDARG
// Step 2: Read void** realVtbl = *(void***)proxy->realPcComObject and cast realVtbl[9] to PFN_Cmd_Close
// Step 3: Return fn((ID3D12GraphicsCommandList*)proxy->realPcComObject)
extern "C" __declspec(dllexport) HRESULT __stdcall VtableSlot9_CmdListClose(ComVtableProxy* proxy) {
    if (!proxy || !proxy->realPcComObject) return E_INVALIDARG;
    
    // Read realVtbl from ComVtableProxy and cast to PFN_Cmd_Close
    void** realVtbl = *(void***)proxy->realPcComObject;
    if (!realVtbl[9]) return E_INVALIDARG;
    
    // Invoke ID3D12GraphicsCommandList::Close and return result
    PFN_Cmd_Close fn = (PFN_Cmd_Close)realVtbl[9];
    HRESULT hr = fn((ID3D12GraphicsCommandList*)proxy->realPcComObject);
    
    // If ID3D12GraphicsCommandList::Close fails, return E_FAIL to prevent further processing
    if (FAILED(hr)) {
        return E_FAIL;
    } else {
        return S_OK;
    }
}

// --- 5. VtableSlot26_ResourceBarrier: Unpack realPcComObject and forward DirectX 12 resource state transitions (slot 26) ---
// Step 1: If !proxy || !proxy->realPcComObject || numBarriers == 0 || !pBarriers return
// Step 2: Read void** realVtbl = *(void***)proxy->realPcComObject and cast realVtbl[26] to PFN_Cmd_ResourceBarrier
// Step 3: Invoke fn((ID3D12GraphicsCommandList*)proxy->realPcComObject, numBarriers, pBarriers)
extern "C" __declspec(dllexport) void __stdcall VtableSlot26_ResourceBarrier(ComVtableProxy* proxy, UINT numBarriers, const D3D12_RESOURCE_BARRIER* pBarriers) {
    if (!proxy || !pBarriers || (numBarriers == 0)) return;
    
    // Read realVtbl from ComVtableProxy and cast to PFN_Cmd_ResourceBarrier
    void** realVtbl = *(void***)proxy->realPcComObject;
    if (!realVtbl[26]) return;
    
    // Invoke fn((ID3D12GraphicsCommandList*)proxy->realPcComObject, numBarriers, pBarriers)
    PFN_Cmd_ResourceBarrier fn = (PFN_Cmd_ResourceBarrier)realVtbl[26];
    fn((ID3D12GraphicsCommandList*)proxy->realPcComObject, numBarriers, pBarriers);
}

// --- 6. VtableSlot13_DrawIndexedInstanced: Unpack realPcComObject and forward indexed 3D mesh draw calls (slot 13) ---
// Step 1: If !proxy || !proxy->realPcComObject || indexCount == 0 return
// Step 2: Read void** realVtbl = *(void***)proxy->realPcComObject and cast realVtbl[13] to PFN_Cmd_DrawIndexedInstanced
// Step 3: Invoke fn((ID3D12GraphicsCommandList*)proxy->realPcComObject, indexCount, instanceCount, startIndex, baseVertex, startInstance)
extern "C" __declspec(dllexport) void __stdcall VtableSlot13_DrawIndexedInstanced(ComVtableProxy* proxy, UINT indexCount, UINT instanceCount, UINT startIndex, INT baseVertex, UINT startInstance) {
    if (!proxy || (indexCount == 0)) return;
    
    // Read realVtbl from ComVtableProxy and cast to PFN_Cmd_DrawIndexedInstanced
    void** realVtbl = *(void***)proxy->realPcComObject;
    if (!realVtbl[13]) return;
    
    // Invoke fn((ID3D12GraphicsCommandList*)proxy->realPcComObject, indexCount, instanceCount, startIndex, baseVertex, startInstance)
    PFN_Cmd_DrawIndexedInstanced fn = (PFN_Cmd_DrawIndexedInstanced)realVtbl[13];
    fn((ID3D12GraphicsCommandList*)proxy->realPcComObject, indexCount, instanceCount, startIndex, baseVertex, startInstance);
}

