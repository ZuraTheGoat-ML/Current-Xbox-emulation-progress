#include <windows.h>
#include <stdint.h>
#include <string.h>


// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XGameLicenseCheckAsync(void* asyncBlock) {
    (void)asyncBlock;
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XGameLicenseCheckResult(void* asyncBlock, bool* isValid) {
    (void)asyncBlock;
    if (isValid) *isValid = true;
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveReadBlobData(void* cont, const char** names, uint32_t cnt, size_t sz, void* data) {
    (void)cont; (void)names; (void)cnt; (void)sz;
    if (data) memset(data, 0, sz);
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XSystemGetAppSpecificDeviceId(size_t sz, char* buf, size_t* used) {
    const char* id = "AXIOM-SERIESX-0001";
    if (used) *used = 19;
    if (!buf || sz < 19) return E_INVALIDARG;
    memcpy(buf, id, 19);
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddAsync(uint32_t opt, void* asyncBlock) {
    (void)opt; struct Ab { void* q; void* c; void (__stdcall *cb)(void*); }; Ab* a = (Ab*)asyncBlock; if (a && a->cb) a->cb(a);
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddResult(void* asyncBlock, void** newUser) {
    (void)asyncBlock;
    static uint64_t kXuid = 0x0009000012345678ULL;
    if (newUser) *newUser = &kXuid;
    return S_OK;
}

// [TEMPLATE FROM xaudio2_9.dll]
extern "C" HRESULT __stdcall AxiomGdk_XAudio2Create(void**, uint32_t);
extern "C" __declspec(dllexport) HRESULT __stdcall XAudio2Create(void** ppXAudio2, uint32_t flags, uint32_t proc) {
    (void)proc;
    return AxiomGdk_XAudio2Create(ppXAudio2, flags);
}


// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetDefaultUser(void** user) {
    static uint64_t kDefXuid = 0x0009000087654321ULL;
    if (user) *user = &kDefXuid;
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetGamertag(void* user, size_t sz, char* gt, size_t* used) {
    (void)user;
    const char* tag = "AxiomPlayer1";
    if (used) *used = 13;
    if (!gt || sz < 13) return E_INVALIDARG;
    memcpy(gt, tag, 13);
    return S_OK;
}

// [TEMPLATE FROM xgameruntime.dll]
extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char* name, const void* data, size_t sz) {
    (void)name; (void)data; (void)sz;
    return S_OK;
}


