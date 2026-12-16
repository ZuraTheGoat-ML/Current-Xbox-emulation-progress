#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

// ============================================================================
// AXIOM-1.3B Multi-Threaded XTaskQueue Runtime (xgameruntime.dll)
// Maps Xbox GameCore XTaskQueue async scheduling onto native Win32 Threadpool
// ============================================================================

typedef struct XTaskQueueObject* XTaskQueueHandle;
typedef void (__stdcall *XTaskQueueCallback)(void* context, bool canceled);

typedef enum XTaskQueuePort {
    XTaskQueuePort_Work = 0,
    XTaskQueuePort_Completion = 1
} XTaskQueuePort;

typedef struct WorkItemContext {
    XTaskQueueCallback callback;
    void* userContext;
} WorkItemContext;

typedef struct XTaskQueueObject {
    PTP_POOL threadPool;
    volatile LONG activeItems;
} XTaskQueueObject;

static VOID CALLBACK Win32PoolTrampoline(PTP_CALLBACK_INSTANCE instance, PVOID param, PTP_WORK work) {
    WorkItemContext* item = (WorkItemContext*)param;
    if (item && item->callback) {
        item->callback(item->userContext, false);
    }
    if (item) free(item);
    CloseThreadpoolWork(work);
}

// --- 1. XTaskQueueCreate: Instantiate Win32 Threadpool-backed XTaskQueueObject ---
// Step 1: If !outQueue return E_INVALIDARG
// Step 2: Allocate XTaskQueueObject via malloc, return E_OUTOFMEMORY if null, zero-init with memset
// Step 3: Call CreateThreadpool(NULL); if null free q and return E_FAIL, else assign q->threadPool, set *outQueue = q, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XTaskQueueCreate(uint32_t workMode, uint32_t completionMode, XTaskQueueHandle* outQueue) {
    if (!outQueue || !(*outQueue)) return E_INVALIDARG;
    
    *outQueue = (XTaskQueueObject*)malloc(sizeof(XTaskQueueObject));
    if (*outQueue == NULL) return E_OUTOFMEMORY;
    memset(*outQueue, 0, sizeof(XTaskQueueObject));
    
    PTP_POOL pool = CreateThreadpool(NULL);
    if (pool == NULL) { free(*outQueue); *outQueue = NULL; return E_FAIL; }
    (*outQueue)->threadPool = pool;
    
    
    return S_OK;
}

// --- 2. XTaskQueueSubmitCallback: Package callback + context and dispatch asynchronously onto Win32 Threadpool ---
// Step 1: If !queue || !callback return E_INVALIDARG
// Step 2: Allocate WorkItemContext via malloc, return E_OUTOFMEMORY if null, assign item->callback = callback and item->userContext = callbackContext
// Step 3: Create PTP_WORK via CreateThreadpoolWork(Win32PoolTrampoline, item, NULL); if null free item and return E_FAIL, else call SubmitThreadpoolWork(work) and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XTaskQueueSubmitCallback(XTaskQueueHandle queue, XTaskQueuePort port, void* callbackContext, XTaskQueueCallback callback) {
    if (!queue || !callback) return E_INVALIDARG;
    
    WorkItemContext* item = (WorkItemContext*)malloc(sizeof(WorkItemContext));
    if (item == NULL) return E_OUTOFMEMORY;
    memset(item, 0, sizeof(WorkItemContext));
    item->callback = callback;
    item->userContext = callbackContext;
    
    PTP_WORK work = CreateThreadpoolWork(Win32PoolTrampoline, item, NULL);
    if (work == NULL) { free(item); return E_FAIL; }
    SubmitThreadpoolWork(work);
    
    return S_OK;
}

// --- 3. XTaskQueueCloseHandle: Release Win32 Threadpool and free XTaskQueueObject ---
// Step 1: If !queue return
// Step 2: If queue->threadPool call CloseThreadpool(queue->threadPool)
// Step 3: Free queue via free(queue)
extern "C" __declspec(dllexport) void __stdcall XTaskQueueCloseHandle(XTaskQueueHandle queue) {
    if (!queue) return;
    
    CloseThreadpool(queue->threadPool);
    free(queue);
}

