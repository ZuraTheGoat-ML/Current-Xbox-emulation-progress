#include "XAsync.h"
#include <stdlib.h>

struct PoolWorkItem {
    XTaskQueueCallback cb;
    void* ctx;
    uint32_t delayMs;
};

static DWORD WINAPI AxiomWorkerThreadProc(LPVOID param) {
    PoolWorkItem* item = (PoolWorkItem*)param;
    if (item->delayMs > 0) Sleep(item->delayMs);
    if (item->cb) item->cb(item->ctx, false);
    free(item);
    return 0;
}

HRESULT AXIOM_GDK_CALL XTaskQueueSubmitDelayedCallback(XTaskQueueHandle queue, XTaskQueuePort, uint32_t delayMs, void* callbackContext, XTaskQueueCallback callback) {
    if (!callback) return E_INVALIDARG;
    // If no queue or Immediate mode with 0 delay, run inline; otherwise dispatch onto real OS worker thread!
    if (!queue && delayMs == 0) {
        callback(callbackContext, false);
        return S_OK;
    }
    PoolWorkItem* item = (PoolWorkItem*)calloc(1, sizeof(PoolWorkItem));
    if (!item) return E_OUTOFMEMORY;
    item->cb = callback; item->ctx = callbackContext; item->delayMs = delayMs;
    HANDLE hTh = CreateThread(NULL, 0, AxiomWorkerThreadProc, item, 0, NULL);
    if (!hTh) { free(item); return E_FAIL; }
    CloseHandle(hTh);
    return S_OK;
}

HRESULT AXIOM_GDK_CALL XTaskQueueSubmitCallback(XTaskQueueHandle queue, XTaskQueuePort port, void* callbackContext, XTaskQueueCallback callback) {
    return XTaskQueueSubmitDelayedCallback(queue, port, 0, callbackContext, callback);
}
