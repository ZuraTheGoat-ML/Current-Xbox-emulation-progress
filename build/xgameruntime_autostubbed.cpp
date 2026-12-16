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


// === AXIOM-1.3B AUTO-GENERATED MISSING EXPORTS ===

extern "C" __declspec(dllexport) HRESULT __stdcall XblInitialize(void) {
    char buf[1024];
    sprintf(buf, "XblInitialize called\n");
    OutputDebugStringA(buf);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XblContextCreateHandle(void) {
    char buf[1024];
    sprintf(buf, "XblContextCreateHandle called\n");
    OutputDebugStringA(buf);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveInitializeProvider(void) {
    char buffer[1024];
    sprintf(buffer, "XGameSaveInitializeProvider called\n");
    OutputDebugStringA(buffer);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameInviteRegisterForEvent(void) {
    char buf[1024];
    sprintf(buf, "XGameInviteRegisterForEvent called\n");
    OutputDebugStringA(buf);
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XStoreCreateContext(void) {
    char buf[1024];
    sprintf(buf, "XStoreCreateContext called\n");
    OutputDebugStringA(buf);
    return S_OK;
}
