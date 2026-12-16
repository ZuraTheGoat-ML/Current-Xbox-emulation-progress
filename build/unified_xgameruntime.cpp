#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef void* XUserHandle;
typedef struct XTaskQueueObject* XTaskQueueHandle;
typedef void (__stdcall *XTaskQueueCallback)(void* context, bool canceled);
typedef HRESULT (__stdcall *PFN_XAudio2Create)(void** ppXAudio2, uint32_t Flags, uint32_t XAudio2Processor);

typedef struct MockXUser { uint64_t xuid; char gamertag[32]; bool signedIn; } MockXUser;
typedef struct XSystemAnalyticsInfo { uint32_t osVersionMajor, osVersionMinor, osVersionBuild; char family[32], form[32]; } XSystemAnalyticsInfo;
typedef struct NormalizedGamepadState { uint32_t buttons; float leftThumbX, leftThumbY, rightTrigger; } NormalizedGamepadState;
typedef struct WorkItemContext { XTaskQueueCallback callback; void* userContext; } WorkItemContext;
typedef struct XTaskQueueObject { PTP_POOL threadPool; } XTaskQueueObject;

static MockXUser g_DefaultUser = { 0x0009000012345678ULL, "AXIOM_Player1", true };

static VOID CALLBACK Win32PoolTrampoline(PTP_CALLBACK_INSTANCE, PVOID param, PTP_WORK work) {
    WorkItemContext* item = (WorkItemContext*)param;
    if (item && item->callback) item->callback(item->userContext, false);
    if (item) free(item);
    CloseThreadpoolWork(work);
}

extern "C" __declspec(dllexport) uint32_t __stdcall XSystemGetDeviceType(void) { return 6; }

extern "C" __declspec(dllexport) HRESULT __stdcall XGameGetXboxTitleId(uint32_t* titleId) {
    if (!titleId) return E_INVALIDARG;
    *titleId = 0x1A2B3C4D;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XSystemGetAnalyticsInfo(XSystemAnalyticsInfo* info) {
    if (!info) return E_INVALIDARG;
    memset(info, 0, sizeof(*info));
    info->osVersionMajor = 10; info->osVersionMinor = 0; info->osVersionBuild = 25398;
    strncpy_s(info->family, "Xbox", sizeof(info->family) - 1);
    strncpy_s(info->form, "Xbox Series X", sizeof(info->form) - 1);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetDefaultUser(XUserHandle* outUser) {
    if (!outUser) return E_INVALIDARG;
    *outUser = &g_DefaultUser;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetGamertag(XUserHandle user, size_t size, char* buffer, size_t* written) {
    if (!user || !buffer || size < 1) return E_INVALIDARG;
    strncpy_s(buffer, size, ((MockXUser*)user)->gamertag, _TRUNCATE);
    if (written) *written = strlen(buffer) + 1;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char* container, const char* blob, const void* data, uint32_t dataSize) {
    if (!container || !blob || !data || dataSize == 0) return E_INVALIDARG;
    CreateDirectoryA("D:\\XboxSaves", NULL);
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", container, blob);
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return E_FAIL;
    DWORD bw = 0; WriteFile(f, data, dataSize, &bw, NULL); CloseHandle(f);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveReadBlobLocal(const char* container, const char* blob, void* outBuffer, uint32_t bufferSize, uint32_t* outBytesRead) {
    if (!container || !blob || !outBuffer || bufferSize == 0 || !outBytesRead) return E_INVALIDARG;
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", container, blob);
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return E_FAIL;
    DWORD br = 0; ReadFile(f, outBuffer, bufferSize, &br, NULL); CloseHandle(f);
    *outBytesRead = br;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XTaskQueueCreate(uint32_t, uint32_t, XTaskQueueHandle* outQueue) {
    if (!outQueue) return E_INVALIDARG;
    XTaskQueueObject* q = (XTaskQueueObject*)malloc(sizeof(XTaskQueueObject));
    if (!q) return E_OUTOFMEMORY;
    q->threadPool = CreateThreadpool(NULL);
    if (!q->threadPool) { free(q); return E_FAIL; }
    *outQueue = q;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XTaskQueueSubmitCallback(XTaskQueueHandle queue, uint32_t, void* ctx, XTaskQueueCallback cb) {
    if (!queue || !cb) return E_INVALIDARG;
    WorkItemContext* item = (WorkItemContext*)malloc(sizeof(WorkItemContext));
    if (!item) return E_OUTOFMEMORY;
    item->callback = cb; item->userContext = ctx;
    PTP_WORK w = CreateThreadpoolWork(Win32PoolTrampoline, item, NULL);
    if (!w) { free(item); return E_FAIL; }
    SubmitThreadpoolWork(w);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall GameInput_PollNormalizedState(uint32_t, NormalizedGamepadState* outState) {
    if (!outState) return E_INVALIDARG;
    memset(outState, 0, sizeof(*outState));
    if ((GetAsyncKeyState(VK_RETURN) & 0x8000) || (GetAsyncKeyState(VK_SPACE) & 0x8000)) outState->buttons |= 1;
    if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) outState->buttons |= 2;
    if (GetAsyncKeyState(VK_LEFT) & 0x8000)   outState->leftThumbX = -1.0f;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000)  outState->leftThumbX = 1.0f;
    if (GetAsyncKeyState(VK_UP) & 0x8000)     outState->leftThumbY = 1.0f;
    if (GetAsyncKeyState(VK_DOWN) & 0x8000)   outState->leftThumbY = -1.0f;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XAudio2Create_LiveForwarder(void** ppXAudio2, uint32_t flags, uint32_t processor) {
    if (!ppXAudio2) return E_INVALIDARG;
    HMODULE hMod = LoadLibraryA("xaudio2_9.dll");
    if (!hMod) return E_FAIL;
    auto fnCreate = (PFN_XAudio2Create)GetProcAddress(hMod, "XAudio2Create");
    return fnCreate ? fnCreate(ppXAudio2, flags, processor) : E_FAIL;
}


extern "C" __declspec(dllexport) HRESULT __stdcall XblAchievementsGetAchievementAsync(void) {
    OutputDebugStringA("XblAchievementsGetAchievementAsync invoked\n");
    return S_OK;
}

// === STATEFUL XASYNCBLOCK ENGINE ===
typedef struct XTaskQueueObject* XTaskQueueHandle;
typedef struct XAsyncBlock XAsyncBlock;
typedef void (__stdcall *XAsyncCompletionRoutine)(XAsyncBlock* asyncBlock);

struct XAsyncBlock {
    XTaskQueueHandle queue;
    void* context;
    XAsyncCompletionRoutine callback;
    uint8_t internal[32];
};

typedef struct AsyncSlotRecord {
    XAsyncBlock* block;
    HRESULT status;
    void* resultHandle;
    bool inUse;
} AsyncSlotRecord;

#define MAX_ASYNC_SLOTS 128
static AsyncSlotRecord g_AsyncTable[MAX_ASYNC_SLOTS] = {};
static uint64_t g_MockUserHandle = 0x0009000012345678ULL;
static uint64_t g_MockSaveProvider = 0x000000005AFE0001ULL;

extern "C" __declspec(dllexport) HRESULT __stdcall XAsync_ScheduleCompletion(XAsyncBlock* asyncBlock, void* resultHandle) {
    if (!asyncBlock) return E_INVALIDARG;
    for (uint32_t i = 0; i < MAX_ASYNC_SLOTS; ++i) {
        if (!g_AsyncTable[i].inUse) {
            g_AsyncTable[i] = { asyncBlock, S_OK, resultHandle, true };
            if (asyncBlock->callback) asyncBlock->callback(asyncBlock);
            return S_OK;
        }
    }
    return E_OUTOFMEMORY;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddAsync(uint32_t, XAsyncBlock* asyncBlock) {
    if (!asyncBlock) return E_INVALIDARG;
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockUserHandle);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddResult(XAsyncBlock* asyncBlock, void** newUser) {
    if (!asyncBlock || !newUser) return E_INVALIDARG;
    for (uint32_t i = 0; i < MAX_ASYNC_SLOTS; ++i) {
        if (g_AsyncTable[i].inUse && g_AsyncTable[i].block == asyncBlock) {
            *newUser = g_AsyncTable[i].resultHandle;
            g_AsyncTable[i].inUse = false;
            return g_AsyncTable[i].status;
        }
    }
    return E_PENDING;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveInitializeProviderAsync(void*, const char*, bool, XAsyncBlock* asyncBlock) {
    if (!asyncBlock) return E_INVALIDARG;
    CreateDirectoryA("D:\\XboxSaves", NULL);
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockSaveProvider);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveInitializeProviderResult(XAsyncBlock* asyncBlock, void** outProvider) {
    if (!asyncBlock || !outProvider) return E_INVALIDARG;
    for (uint32_t i = 0; i < MAX_ASYNC_SLOTS; ++i) {
        if (g_AsyncTable[i].inUse && g_AsyncTable[i].block == asyncBlock) {
            *outProvider = g_AsyncTable[i].resultHandle;
            g_AsyncTable[i].inUse = false;
            return g_AsyncTable[i].status;
        }
    }
    return E_PENDING;
}


// === STATEFUL XGAMESAVE CONTAINER & TRANSACTIONAL UPDATE ENGINE ===
typedef struct XGameSaveContainerObject {
    char name[128];
    char displayName[128];
} XGameSaveContainerObject;

typedef struct PendingSaveBlob {
    char blobName[128];
    uint8_t* data;
    uint32_t size;
    bool active;
} PendingSaveBlob;

#define MAX_BATCH_BLOBS 16
typedef struct XGameSaveUpdateObject {
    XGameSaveContainerObject* container;
    PendingSaveBlob blobs[MAX_BATCH_BLOBS];
} XGameSaveUpdateObject;

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveCreateContainer(
    void* provider,
    const char* containerName,
    XGameSaveContainerObject** outContainer
) {
    if (!containerName || !outContainer) return E_INVALIDARG;
    XGameSaveContainerObject* c = (XGameSaveContainerObject*)malloc(sizeof(XGameSaveContainerObject));
    if (!c) return E_OUTOFMEMORY;
    memset(c, 0, sizeof(*c));
    strncpy_s(c->name, containerName, sizeof(c->name) - 1);
    strncpy_s(c->displayName, containerName, sizeof(c->displayName) - 1);

    CreateDirectoryA("D:\\XboxSaves", NULL);
    char dirPath[MAX_PATH];
    snprintf(dirPath, MAX_PATH, "D:\\XboxSaves\\%s", c->name);
    CreateDirectoryA(dirPath, NULL);

    *outContainer = c;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveCreateUpdate(
    XGameSaveContainerObject* container,
    const char* containerDisplayName,
    XGameSaveUpdateObject** outUpdate
) {
    if (!container || !outUpdate) return E_INVALIDARG;
    if (containerDisplayName) {
        strncpy_s(container->displayName, containerDisplayName, sizeof(container->displayName) - 1);
    }
    XGameSaveUpdateObject* u = (XGameSaveUpdateObject*)malloc(sizeof(XGameSaveUpdateObject));
    if (!u) return E_OUTOFMEMORY;
    memset(u, 0, sizeof(*u));
    u->container = container;
    *outUpdate = u;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveSubmitBlobWrite(
    XGameSaveUpdateObject* update,
    const char* blobName,
    const uint8_t* data,
    size_t byteCount
) {
    if (!update || !blobName || !data || byteCount == 0) return E_INVALIDARG;
    for (int i = 0; i < MAX_BATCH_BLOBS; ++i) {
        if (!update->blobs[i].active) {
            uint8_t* copy = (uint8_t*)malloc(byteCount);
            if (!copy) return E_OUTOFMEMORY;
            memcpy(copy, data, byteCount);
            strncpy_s(update->blobs[i].blobName, blobName, sizeof(update->blobs[i].blobName) - 1);
            update->blobs[i].data = copy;
            update->blobs[i].size = (uint32_t)byteCount;
            update->blobs[i].active = true;
            return S_OK;
        }
    }
    return E_OUTOFMEMORY;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveSubmitUpdate(XGameSaveUpdateObject* update) {
    if (!update || !update->container) return E_INVALIDARG;
    for (int i = 0; i < MAX_BATCH_BLOBS; ++i) {
        if (update->blobs[i].active) {
            char filePath[MAX_PATH];
            snprintf(filePath, MAX_PATH, "D:\\XboxSaves\\%s\\%s.blob", update->container->name, update->blobs[i].blobName);
            HANDLE f = CreateFileA(filePath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (f == INVALID_HANDLE_VALUE) return E_FAIL;
            DWORD bw = 0;
            WriteFile(f, update->blobs[i].data, update->blobs[i].size, &bw, NULL);
            CloseHandle(f);
            free(update->blobs[i].data);
            update->blobs[i].data = nullptr;
            update->blobs[i].active = false;
        }
    }
    return S_OK;
}

extern "C" __declspec(dllexport) void __stdcall XGameSaveCloseUpdate(XGameSaveUpdateObject* update) {
    if (!update) return;
    for (int i = 0; i < MAX_BATCH_BLOBS; ++i) {
        if (update->blobs[i].active && update->blobs[i].data) free(update->blobs[i].data);
    }
    free(update);
}

extern "C" __declspec(dllexport) void __stdcall XGameSaveCloseContainer(XGameSaveContainerObject* container) {
    if (container) free(container);
}

// === XGAMESAVE BLOB ENUMERATION & MULTI-BLOB READBACK ===
typedef struct XGameSaveBlobInfo {
    char name[128];
    uint32_t size;
} XGameSaveBlobInfo;

typedef struct XGameSaveBlob {
    XGameSaveBlobInfo info;
    uint8_t* data;
} XGameSaveBlob;

typedef bool (__stdcall *XGameSaveBlobInfoCallback)(const XGameSaveBlobInfo* info, void* context);

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveEnumerateBlobInfo(
    XGameSaveContainerObject* container,
    void* context,
    XGameSaveBlobInfoCallback callback
) {
    if (!container || !callback) return E_INVALIDARG;
    char searchPattern[MAX_PATH];
    snprintf(searchPattern, MAX_PATH, "D:\\XboxSaves\\%s\\*.blob", container->name);

    WIN32_FIND_DATAA fd = {};
    HANDLE hFind = FindFirstFileA(searchPattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) return S_OK;

    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            XGameSaveBlobInfo bi = {};
            strncpy_s(bi.name, fd.cFileName, sizeof(bi.name) - 1);
            char* dot = strrchr(bi.name, '.');
            if (dot) *dot = '\0';
            bi.size = fd.nFileSizeLow;
            if (!callback(&bi, context)) break;
        }
    } while (FindNextFileA(hFind, &fd));

    FindClose(hFind);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveReadBlobData(
    XGameSaveContainerObject* container,
    const char** blobNames,
    uint32_t* countOfBlobs,
    size_t blobsSize,
    XGameSaveBlob* blobData
) {
    if (!container || !blobNames || !countOfBlobs || !blobData) return E_INVALIDARG;
    uint32_t requested = *countOfBlobs;
    uint32_t loaded = 0;
    uint8_t* cursor = (uint8_t*)blobData + (requested * sizeof(XGameSaveBlob));
    uint8_t* endPtr = (uint8_t*)blobData + blobsSize;

    for (uint32_t i = 0; i < requested; ++i) {
        char filePath[MAX_PATH];
        snprintf(filePath, MAX_PATH, "D:\\XboxSaves\\%s\\%s.blob", container->name, blobNames[i]);
        HANDLE f = CreateFileA(filePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f == INVALID_HANDLE_VALUE) continue;

        DWORD fSize = GetFileSize(f, NULL);
        if (cursor + fSize > endPtr) { CloseHandle(f); return E_NOT_SUFFICIENT_BUFFER; }

        DWORD br = 0;
        ReadFile(f, cursor, fSize, &br, NULL);
        CloseHandle(f);

        strncpy_s(blobData[loaded].info.name, blobNames[i], sizeof(blobData[loaded].info.name) - 1);
        blobData[loaded].info.size = br;
        blobData[loaded].data = cursor;
        cursor += br;
        ++loaded;
    }
    *countOfBlobs = loaded;
    return S_OK;
}

// === STATEFUL XBOX LIVE (XSAPI) CONTEXT, SOCIAL, PRESENCE & LICENSING ===
typedef struct XblContextObject {
    void* userHandle;
    uint64_t xuid;
    char scid[64];
    bool connected;
} XblContextObject;

typedef struct XblSocialRelationshipResult {
    uint32_t totalCount;
    uint64_t friendXuids[4];
} XblSocialRelationshipResult;

static XblSocialRelationshipResult g_MockFriends = { 2, { 0x0009000088776655ULL, 0x0009000044332211ULL, 0, 0 } };
static uint32_t g_MockLicenseValid = 1;

extern "C" __declspec(dllexport) HRESULT __stdcall XblContextCreateHandle(void* user, XblContextObject** outContext) {
    if (!user || !outContext) return E_INVALIDARG;
    XblContextObject* ctx = (XblContextObject*)malloc(sizeof(XblContextObject));
    if (!ctx) return E_OUTOFMEMORY;
    memset(ctx, 0, sizeof(*ctx));
    ctx->userHandle = user;
    ctx->xuid = 0x0009000012345678ULL;
    strncpy_s(ctx->scid, "00000000-0000-0000-0000-00001A2B3C4D", sizeof(ctx->scid) - 1);
    ctx->connected = true;
    *outContext = ctx;
    return S_OK;
}

extern "C" __declspec(dllexport) void __stdcall XblContextCloseHandle(XblContextObject* ctx) {
    if (ctx) free(ctx);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XblSocialGetSocialRelationshipsAsync(
    XblContextObject* ctx,
    uint64_t xboxUserId,
    uint32_t filter,
    size_t startIndex,
    size_t maxItems,
    XAsyncBlock* asyncBlock
) {
    if (!ctx || !asyncBlock) return E_INVALIDARG;
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockFriends);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XblSocialGetSocialRelationshipsResult(
    XAsyncBlock* asyncBlock,
    XblSocialRelationshipResult** outResultHandle
) {
    if (!asyncBlock || !outResultHandle) return E_INVALIDARG;
    return XUserAddResult(asyncBlock, (void**)outResultHandle);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XblPresenceSetPresenceAsync(
    XblContextObject* ctx,
    bool isUserInTitle,
    void* richPresenceIds,
    XAsyncBlock* asyncBlock
) {
    if (!ctx || !asyncBlock) return E_INVALIDARG;
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockLicenseValid);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameLicenseCheckAsync(uint32_t titleId, XAsyncBlock* asyncBlock) {
    if (!asyncBlock) return E_INVALIDARG;
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockLicenseValid);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameLicenseCheckResult(XAsyncBlock* asyncBlock, bool* outIsLicensed) {
    if (!asyncBlock || !outIsLicensed) return E_INVALIDARG;
    uint32_t* valPtr = nullptr;
    HRESULT hr = XUserAddResult(asyncBlock, (void**)&valPtr);
    if (SUCCEEDED(hr) && valPtr) *outIsLicensed = (*valPtr != 0);
    return hr;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XSystemGetAppSpecificDeviceId(size_t size, char* id, size_t* used) {
    if (!id || size < 16) return E_INVALIDARG;
    strcpy_s(id, size, "AXIOM-DEV-0001"); if (used) *used = 15; return S_OK;
}
extern "C" __declspec(dllexport) HRESULT __stdcall XblGetScid(const char** scid) {
    if (!scid) return E_INVALIDARG; *scid = "00000000-0000-0000-0000-00001A2B3C4D"; return S_OK;
}
extern "C" __declspec(dllexport) HRESULT __stdcall XblAchievementsUpdateAchievementAsync(void*, uint64_t, const char*, uint32_t, XAsyncBlock* ab) { return XAsync_ScheduleCompletion(ab, nullptr); }
extern "C" __declspec(dllexport) HRESULT __stdcall XblMultiplayerWriteSessionAsync(void*, void* s, uint32_t, XAsyncBlock* ab) { return XAsync_ScheduleCompletion(ab, s); }
extern "C" __declspec(dllexport) HRESULT __stdcall XblMultiplayerWriteSessionResult(XAsyncBlock* ab, void** outS) { return XUserAddResult(ab, outS); }
extern "C" __declspec(dllexport) HRESULT __stdcall XblUserStatisticsGetSingleUserStatisticAsync(void*, uint64_t, const char*, const char*, XAsyncBlock* ab) { return XAsync_ScheduleCompletion(ab, nullptr); }
extern "C" __declspec(dllexport) HRESULT __stdcall XblUserStatisticsGetSingleUserStatisticResult(XAsyncBlock*, size_t, void*, void**, size_t* used) { if (used) *used = 0; return S_OK; }
extern "C" __declspec(dllexport) HRESULT __stdcall XStoreQueryAddOnLicensesAsync(void*, XAsyncBlock* ab) { return XAsync_ScheduleCompletion(ab, nullptr); }
extern "C" __declspec(dllexport) HRESULT __stdcall XStoreShowRateAndReviewUIAsync(void*, XAsyncBlock* ab) { return XAsync_ScheduleCompletion(ab, nullptr); }
extern "C" __declspec(dllexport) HRESULT __stdcall XPackageEnumeratePackages(uint32_t, uint32_t, void*, void*) { return S_OK; }
extern "C" __declspec(dllexport) HRESULT __stdcall XGameInviteUnregisterForEvent(uint64_t, bool) { return S_OK; }
extern "C" __declspec(dllexport) HRESULT __stdcall XThreadSetTimeSensitive(bool ts) { return SetThreadPriority(GetCurrentThread(), ts ? THREAD_PRIORITY_HIGHEST : THREAD_PRIORITY_NORMAL) ? S_OK : E_FAIL; }
extern "C" __declspec(dllexport) HRESULT __stdcall XGameUiShowMessageDialogAsync(XAsyncBlock* ab, const char*, const char*, const char*, const char*, const char*, uint32_t, uint32_t) { return XAsync_ScheduleCompletion(ab, nullptr); }
extern "C" __declspec(dllexport) HRESULT __stdcall XGameUiShowMessageDialogResult(XAsyncBlock*, uint32_t* btn) { if (btn) *btn = 0; return S_OK; }
