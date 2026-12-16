#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ============================================================================
// AXIOM-1.3B Extended Xbox GameCore Runtime (XSystem, XGame, XGameSave Read)
// ============================================================================

typedef enum XSystemDeviceType {
    XSystemDeviceType_Unknown = 0,
    XSystemDeviceType_Pc = 1,
    XSystemDeviceType_XboxOne = 2,
    XSystemDeviceType_XboxScarlettLockhart = 5, // Series S
    XSystemDeviceType_XboxScarlettAnaconda = 6  // Series X
} XSystemDeviceType;

typedef struct XSystemAnalyticsInfo {
    uint32_t osVersionMajor;
    uint32_t osVersionMinor;
    uint32_t osVersionBuild;
    char family[32];
    char form[32];
} XSystemAnalyticsInfo;

// --- 1. XSystemGetDeviceType: Report spoofed Xbox Series X (Anaconda) hardware identity to target game ---
// Step 1: Return XSystemDeviceType_XboxScarlettAnaconda (6)
extern "C" __declspec(dllexport) XSystemDeviceType __stdcall XSystemGetDeviceType(void) {
    return XSystemDeviceType_XboxScarlettAnaconda;
}

// --- 2. XSystemGetAnalyticsInfo: Populate Xbox Series X OS version & console family metadata ---
// Step 1: If !info return E_INVALIDARG
// Step 2: Zero-init *info via memset, set osVersionMajor = 10, osVersionMinor = 0, osVersionBuild = 25398
// Step 3: Copy "Xbox" into info->family and "Xbox Series X" into info->form via strncpy_s and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XSystemGetAnalyticsInfo(XSystemAnalyticsInfo* info) {
    if (!info) {
        return E_INVALIDARG;
    }
    
    memset(info, 0, sizeof(*info));
    info->osVersionMajor = 10;
    info->osVersionMinor = 0;
    info->osVersionBuild = 25398;
    strncpy_s(info->family, "Xbox", sizeof(info->family) - 1);
    strncpy_s(info->form, "Xbox Series X", sizeof(info->form) - 1);
    
    return S_OK;
}

// --- 3. XGameGetXboxTitleId: Return valid non-zero Title ID so licensing & save containers initialize ---
// Step 1: If !titleId return E_INVALIDARG
// Step 2: Assign *titleId = 0x1A2B3C4D and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XGameGetXboxTitleId(uint32_t* titleId) {
    if (!titleId) {
        return E_INVALIDARG;
    }
    
    *titleId = 0x1A2B3C4D;
    return S_OK;
}

// --- 4. XGameSaveReadBlobLocal: Read persisted save blob from D:\XboxSaves\ into game buffer ---
// Step 1: If !container || !blob || !outBuffer || bufferSize == 0 || !outBytesRead return E_INVALIDARG
// Step 2: Format path into char path[MAX_PATH] using snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", container, blob)
// Step 3: Open file via CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL); if INVALID_HANDLE_VALUE return E_FAIL, call ReadFile into outBuffer, store bytesRead into *outBytesRead, CloseHandle, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveReadBlobLocal(const char* container, const char* blob, void* outBuffer, uint32_t bufferSize, uint32_t* outBytesRead) {
    if (!container || !blob || !outBuffer || bufferSize == 0 || !outBytesRead) {
        return E_INVALIDARG;
    }
    
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", container, blob);
    
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return E_FAIL;
    }
    
    DWORD bytesRead = 0;
    ReadFile(file, outBuffer, bufferSize, &bytesRead, NULL);
    CloseHandle(file);
    
    *outBytesRead = bytesRead;
    return S_OK;
}
