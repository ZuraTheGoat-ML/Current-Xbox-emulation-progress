#include "XGameSave.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct XTaskQueueObject { XTaskQueueDispatchMode workMode, compMode; XAsyncBlock* pendingManualComp; };
struct AsyncInternalState { HRESULT status; HANDLE doneEvent; void* resultPtr; size_t resultSize; };
struct XGameSaveProvider { char rootDir[MAX_PATH]; };
struct XGameSaveContainer { char dirPath[MAX_PATH]; };
struct PendingBlobWrite { char name[128]; uint8_t* bytes; size_t size; };
struct XGameSaveUpdate { XGameSaveContainer* container; PendingBlobWrite writes[16]; uint32_t writeCount; };

static AsyncInternalState* GetAsyncState(XAsyncBlock* ab) { return (AsyncInternalState*)(ab->internal); }

static void CompleteAsyncBlock(XAsyncBlock* ab, HRESULT hr, void* resPtr, size_t resSz) {
    AsyncInternalState* st = GetAsyncState(ab);
    st->resultPtr = resPtr; st->resultSize = resSz; st->status = hr;
    if (st->doneEvent) SetEvent(st->doneEvent);
    if (ab->queue && ab->queue->compMode == XTaskQueueDispatchMode_Manual) ab->queue->pendingManualComp = ab;
    else if (ab->callback) ab->callback(ab);
}

HRESULT AXIOM_GDK_CALL XTaskQueueCreate(XTaskQueueDispatchMode w, XTaskQueueDispatchMode c, XTaskQueueHandle* q) {
    if (!q) return E_INVALIDARG;
    XTaskQueueObject* obj = (XTaskQueueObject*)calloc(1, sizeof(XTaskQueueObject));
    if (!obj) return E_OUTOFMEMORY;
    obj->workMode = w; obj->compMode = c; *q = obj; return S_OK;
}
void AXIOM_GDK_CALL XTaskQueueCloseHandle(XTaskQueueHandle q) { if (q) free(q); }
bool AXIOM_GDK_CALL XTaskQueueDispatch(XTaskQueueHandle q, XTaskQueuePort p, uint32_t) {
    if (!q || p != XTaskQueuePort_Completion || !q->pendingManualComp) return false;
    XAsyncBlock* ab = q->pendingManualComp; q->pendingManualComp = nullptr;
    if (ab->callback) ab->callback(ab); return true;
}
HRESULT AXIOM_GDK_CALL XAsyncGetStatus(XAsyncBlock* ab, bool wait) {
    if (!ab) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab);
    if (wait && st->doneEvent) WaitForSingleObject(st->doneEvent, INFINITE);
    return st->status;
}

HRESULT AXIOM_GDK_CALL XGameSaveInitializeProviderAsync(void*, const char* cfg, bool, XAsyncBlock* ab) {
    if (!cfg || !ab) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab); memset(st, 0, sizeof(*st));
    st->status = E_PENDING; st->doneEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    XGameSaveProvider* prov = (XGameSaveProvider*)calloc(1, sizeof(XGameSaveProvider));
    if (!prov) { CompleteAsyncBlock(ab, E_OUTOFMEMORY, nullptr, 0); return E_OUTOFMEMORY; }
    CreateDirectoryA("D:\\axiom-proof\\out\\saves", NULL);
    sprintf_s(prov->rootDir, "D:\\axiom-proof\\out\\saves\\%s", cfg);
    CreateDirectoryA(prov->rootDir, NULL);
    CompleteAsyncBlock(ab, S_OK, prov, sizeof(*prov)); return S_OK;
}
HRESULT AXIOM_GDK_CALL XGameSaveInitializeProviderResult(XAsyncBlock* ab, XGameSaveProviderHandle* out) {
    if (!ab || !out) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab);
    if (st->doneEvent) { CloseHandle(st->doneEvent); st->doneEvent = NULL; }
    *out = (XGameSaveProviderHandle)st->resultPtr; return st->status;
}
void AXIOM_GDK_CALL XGameSaveCloseProvider(XGameSaveProviderHandle p) { if (p) free(p); }

HRESULT AXIOM_GDK_CALL XGameSaveCreateContainer(XGameSaveProviderHandle p, const char* name, XGameSaveContainerHandle* out) {
    if (!p || !name || !out) return E_INVALIDARG;
    XGameSaveContainer* c = (XGameSaveContainer*)calloc(1, sizeof(XGameSaveContainer));
    if (!c) return E_OUTOFMEMORY;
    sprintf_s(c->dirPath, "%s\\%s", p->rootDir, name);
    CreateDirectoryA(c->dirPath, NULL);
    *out = c; return S_OK;
}
void AXIOM_GDK_CALL XGameSaveCloseContainer(XGameSaveContainerHandle c) { if (c) free(c); }

HRESULT AXIOM_GDK_CALL XGameSaveCreateUpdate(XGameSaveContainerHandle c, const char*, XGameSaveUpdateHandle* out) {
    if (!c || !out) return E_INVALIDARG;
    XGameSaveUpdate* u = (XGameSaveUpdate*)calloc(1, sizeof(XGameSaveUpdate));
    if (!u) return E_OUTOFMEMORY;
    u->container = c; *out = u; return S_OK;
}
HRESULT AXIOM_GDK_CALL XGameSaveSubmitBlobWrite(XGameSaveUpdateHandle u, const char* name, const uint8_t* data, size_t sz) {
    if (!u || !name || (!data && sz > 0) || u->writeCount >= 16) return E_INVALIDARG;
    PendingBlobWrite* w = &u->writes[u->writeCount++];
    sprintf_s(w->name, "%s", name); w->size = sz;
    w->bytes = (uint8_t*)malloc(sz ? sz : 1);
    if (!w->bytes) return E_OUTOFMEMORY;
    if (sz > 0) memcpy(w->bytes, data, sz);
    return S_OK;
}
HRESULT AXIOM_GDK_CALL XGameSaveSubmitUpdateAsync(XGameSaveUpdateHandle u, XAsyncBlock* ab) {
    if (!u || !ab) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab); memset(st, 0, sizeof(*st));
    st->status = E_PENDING; st->doneEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    for (uint32_t i = 0; i < u->writeCount; ++i) {
        char fpPath[MAX_PATH] = {}; sprintf_s(fpPath, "%s\\%s.bin", u->container->dirPath, u->writes[i].name);
        FILE* fp = nullptr;
        if (fopen_s(&fp, fpPath, "wb") != 0 || !fp) { CompleteAsyncBlock(ab, E_FAIL, nullptr, 0); return E_FAIL; }
        if (u->writes[i].size > 0) fwrite(u->writes[i].bytes, 1, u->writes[i].size, fp);
        fclose(fp);
    }
    CompleteAsyncBlock(ab, S_OK, nullptr, 0); return S_OK;
}
HRESULT AXIOM_GDK_CALL XGameSaveSubmitUpdateResult(XAsyncBlock* ab) {
    if (!ab) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab);
    if (st->doneEvent) { CloseHandle(st->doneEvent); st->doneEvent = NULL; }
    return st->status;
}
void AXIOM_GDK_CALL XGameSaveCloseUpdate(XGameSaveUpdateHandle u) {
    if (!u) return;
    for (uint32_t i = 0; i < u->writeCount; ++i) if (u->writes[i].bytes) free(u->writes[i].bytes);
    free(u);
}
HRESULT AXIOM_GDK_CALL XGameSaveReadBlobDataAsync(XGameSaveContainerHandle c, const char** names, uint32_t cnt, XAsyncBlock* ab) {
    if (!c || !names || cnt == 0 || !ab) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab); memset(st, 0, sizeof(*st));
    st->status = E_PENDING; st->doneEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    char fpPath[MAX_PATH] = {}; sprintf_s(fpPath, "%s\\%s.bin", c->dirPath, names[0]);
    FILE* fp = nullptr;
    if (fopen_s(&fp, fpPath, "rb") != 0 || !fp) { CompleteAsyncBlock(ab, HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND), nullptr, 0); return S_OK; }
    fseek(fp, 0, SEEK_END); long sz = ftell(fp); fseek(fp, 0, SEEK_SET);
    uint8_t* buf = (uint8_t*)malloc(sz > 0 ? (size_t)sz : 1);
    if (sz > 0) fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    CompleteAsyncBlock(ab, S_OK, buf, (size_t)sz); return S_OK;
}
HRESULT AXIOM_GDK_CALL XGameSaveReadBlobDataResult(XAsyncBlock* ab, size_t sz, XGameSaveBlob* out) {
    if (!ab || !out || sz < sizeof(XGameSaveBlob)) return E_INVALIDARG;
    AsyncInternalState* st = GetAsyncState(ab);
    if (st->doneEvent) { CloseHandle(st->doneEvent); st->doneEvent = NULL; }
    if (FAILED(st->status)) return st->status;
    out[0].info.name = "save_slot_0"; out[0].info.size = (uint32_t)st->resultSize; out[0].data = (uint8_t*)st->resultPtr;
    return S_OK;
}
