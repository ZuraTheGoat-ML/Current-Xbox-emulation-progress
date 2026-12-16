#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct XAsyncBlock XAsyncBlock;
typedef void (__stdcall *XAsyncCompletionRoutine)(XAsyncBlock*);
struct XAsyncBlock { void* queue; void* context; XAsyncCompletionRoutine callback; uint8_t internal[32]; };
typedef struct XblSocialRelationshipResult { uint32_t totalCount; uint64_t friendXuids[4]; } XblSocialRelationshipResult;

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_StripEmbeddedRootSignature(const void*, size_t, void**, size_t*, bool*);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetDefaultUser(void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XblContextCreateHandle(void*, void**);
extern "C" __declspec(dllimport) void    __stdcall XblContextCloseHandle(void*);
extern "C" __declspec(dllimport) HRESULT __stdcall XblSocialGetSocialRelationshipsAsync(void*, uint64_t, uint32_t, size_t, size_t, XAsyncBlock*);
extern "C" __declspec(dllimport) HRESULT __stdcall XblSocialGetSocialRelationshipsResult(XAsyncBlock*, XblSocialRelationshipResult**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameLicenseCheckAsync(uint32_t, XAsyncBlock*);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameLicenseCheckResult(XAsyncBlock*, bool*);

static void __stdcall OnSocialLoaded(XAsyncBlock* ab) {
    XblSocialRelationshipResult* res = nullptr;
    HRESULT hr = XblSocialGetSocialRelationshipsResult(ab, &res);
    printf("[2] XSAPI Social Graph HR=0x%08lX | Friends=%u (Friend0=0x%llX)\n", hr, res->totalCount, res->friendXuids[0]);
}

static void __stdcall OnLicenseChecked(XAsyncBlock* ab) {
    bool licensed = false;
    HRESULT hr = XGameLicenseCheckResult(ab, &licensed);
    printf("[3] XGameLicenseCheck HR=0x%08lX | TitleLicensed=%s\n", hr, licensed ? "TRUE" : "FALSE");
}

int main() {
    // Build synthetic DXBC container with 2 chunks: 'DXIL' (20B) + embedded 'RTS0' (16B)
    uint8_t blob[92] = {};
    uint32_t magic = 0x43425844, total = 92, chunks = 2, off0 = 40, off1 = 68;
    uint32_t tag0 = 0x4C495844, sz0 = 20, tag1 = 0x30535452, sz1 = 16;
    memcpy(blob + 0, &magic, 4); memcpy(blob + 24, &total, 4); memcpy(blob + 28, &chunks, 4);
    memcpy(blob + 32, &off0, 4); memcpy(blob + 36, &off1, 4);
    memcpy(blob + 40, &tag0, 4); memcpy(blob + 44, &sz0, 4);
    memcpy(blob + 68, &tag1, 4); memcpy(blob + 72, &sz1, 4);

    void* cleanBlob = nullptr; size_t cleanSize = 0; bool hadRts0 = false;
    HRESULT hrRts = D3D12X_StripEmbeddedRootSignature(blob, sizeof(blob), &cleanBlob, &cleanSize, &hadRts0);
    printf("[1] DXIL RTS0 Stripper HR=0x%08lX | StrippedRTS0=%d | Size: %zu -> %zu bytes\n",
           hrRts, hadRts0, sizeof(blob), cleanSize);
    if (cleanBlob) free(cleanBlob);

    void* user = nullptr; void* xblCtx = nullptr;
    XUserGetDefaultUser(&user);
    XblContextCreateHandle(user, &xblCtx);

    XAsyncBlock socialAsync = { nullptr, nullptr, OnSocialLoaded, {} };
    XblSocialGetSocialRelationshipsAsync(xblCtx, 0x0009000012345678ULL, 0, 0, 10, &socialAsync);

    XAsyncBlock licAsync = { nullptr, nullptr, OnLicenseChecked, {} };
    XGameLicenseCheckAsync(0x1A2B3C4D, &licAsync);

    XblContextCloseHandle(xblCtx);
    return 0;
}
