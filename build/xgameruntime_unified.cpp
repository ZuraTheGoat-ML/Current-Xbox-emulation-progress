#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef void* XUserHandle;
typedef struct MockXUser {
    uint64_t xuid;
    char gamertag[32];
    bool signedIn;
} MockXUser;

static MockXUser g_DefaultUser = { 0x0009000012345678ULL, "AXIOM_Player1", true };

static void LogRuntime(const char* msg) {
    FILE* f = fopen("D:\\axiom_shim.log", "a");
    if (f) { fprintf(f, "[xgameruntime.dll] %s\n", msg); fclose(f); }
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetDefaultUser(XUserHandle* outUser) {
    if (!outUser) return E_INVALIDARG;
    *outUser = &g_DefaultUser;
    LogRuntime("XUserGetDefaultUser -> Returned AXIOM_Player1");
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetGamertag(XUserHandle user, size_t size, char* buffer, size_t* written) {
    if (!user || !buffer || size < 1) return E_INVALIDARG;
    MockXUser* mock = (MockXUser*)user;
    strncpy_s(buffer, size, mock->gamertag, _TRUNCATE);
    if (written) *written = strlen(buffer) + 1;
    LogRuntime("XUserGetGamertag -> Copied Gamertag string");
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char* container, const char* blob, const void* data, uint32_t dataSize) {
    if (!container || !blob || !data || dataSize == 0) return E_INVALIDARG;
    CreateDirectoryA("D:\\XboxSaves", NULL);
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", container, blob);
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return E_FAIL;
    DWORD bytesWritten = 0;
    WriteFile(f, data, dataSize, &bytesWritten, NULL);
    CloseHandle(f);
    LogRuntime("XGameSaveWriteBlobLocal -> Saved blob to D:\\XboxSaves");
    return S_OK;
}
