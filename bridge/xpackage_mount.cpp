#include "XPackage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct XPackageMount {
    char packageId[128];
    char mountPath[MAX_PATH];
};

struct AsyncMountState {
    HRESULT status;
    HANDLE  doneEvent;
    void*   resultPtr;
    size_t  resultSize;
};

HRESULT AXIOM_GDK_CALL XPackageMountWithUiAsync(const char* packageIdentifier, XAsyncBlock* asyncBlock) {
    if (!packageIdentifier || !asyncBlock) return E_INVALIDARG;
    AsyncMountState* st = (AsyncMountState*)(asyncBlock->internal);
    memset(st, 0, sizeof(*st));
    st->doneEvent = CreateEventA(NULL, TRUE, FALSE, NULL);

    XPackageMount* m = (XPackageMount*)calloc(1, sizeof(XPackageMount));
    if (!m) { st->status = E_OUTOFMEMORY; if (st->doneEvent) SetEvent(st->doneEvent); return E_OUTOFMEMORY; }
    sprintf_s(m->packageId, "%s", packageIdentifier);
    CreateDirectoryA("D:\\axiom-proof\\out\\mounts", NULL);
    sprintf_s(m->mountPath, "D:\\axiom-proof\\out\\mounts\\%s", packageIdentifier);
    CreateDirectoryA(m->mountPath, NULL);

    st->resultPtr = m;
    st->resultSize = sizeof(*m);
    st->status = S_OK;
    if (st->doneEvent) SetEvent(st->doneEvent);
    if (asyncBlock->callback) asyncBlock->callback(asyncBlock);
    return S_OK;
}

HRESULT AXIOM_GDK_CALL XPackageMountWithUiResult(XAsyncBlock* asyncBlock, XPackageMountHandle* mount) {
    if (!asyncBlock || !mount) return E_INVALIDARG;
    AsyncMountState* st = (AsyncMountState*)(asyncBlock->internal);
    if (st->doneEvent) { CloseHandle(st->doneEvent); st->doneEvent = NULL; }
    *mount = (XPackageMountHandle)st->resultPtr;
    return st->status;
}

HRESULT AXIOM_GDK_CALL XPackageGetMountPathSize(XPackageMountHandle mount, size_t* pathSize) {
    if (!mount || !pathSize) return E_INVALIDARG;
    *pathSize = strlen(mount->mountPath) + 1;
    return S_OK;
}

HRESULT AXIOM_GDK_CALL XPackageGetMountPath(XPackageMountHandle mount, size_t pathSize, char* path) {
    if (!mount || !path || pathSize < strlen(mount->mountPath) + 1) return E_INVALIDARG;
    strcpy_s(path, pathSize, mount->mountPath);
    return S_OK;
}

void AXIOM_GDK_CALL XPackageCloseMountHandle(XPackageMountHandle mount) {
    if (mount) free(mount);
}

HRESULT AXIOM_GDK_CALL XPackageFindChunkAvailability(const char* packageIdentifier, uint32_t selectorCount, const XPackageChunkSelector* selectors, XPackageChunkAvailability* availability) {
    if (!packageIdentifier || (selectorCount > 0 && !selectors) || !availability) return E_INVALIDARG;
    *availability = XPackageChunkAvailability_Ready;
    return S_OK;
}

HRESULT AXIOM_GDK_CALL XPackageEnumeratePackages(XPackageKind kind, XPackageEnumerationScope, void* context, XPackageEnumerationCallback callback) {
    if (!callback) return E_INVALIDARG;
    XPackageDetails det = {};
    det.packageIdentifier = (kind == XPackageKind_Content) ? "DLC_EXPANSION_01" : "BASE_GAME_00";
    det.version = "1.0.0.0";
    det.kind = kind;
    det.displayName = (kind == XPackageKind_Content) ? "AXIOM Expansion Pack 1" : "AXIOM Base Title";
    det.publisher = "AXIOM Runtime";
    det.storeId = "9NBLGGH00001";
    det.installing = false;
    det.index = 0;
    det.count = 1;
    callback(context, &det);
    return S_OK;
}
