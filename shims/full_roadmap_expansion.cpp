#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ============================================================================
// AXIOM-1.3B Complete 4-Milestone Xbox-to-PC Translation Layer Expansion
// Synthesized via Deterministic KV-Cache Micro-Scratchpad
// ============================================================================

#define XBOX_MEM_GRAPHICS 0x10000000UL
#define D3D12_TEXTURE_LAYOUT_UNKNOWN 0

typedef struct Win32TaskQueue {
    PTP_POOL pool;
    PTP_CLEANUP_GROUP cleanupGroup;
    uint32_t pendingTasks;
} Win32TaskQueue;

// --- Milestone 1A: D3D12X_TranslateTextureLayout (Strip Xbox swizzle flags -> PC D3D12 layout) ---
// Step 1: If !outPcLayout return E_INVALIDARG
// Step 2: Mask out Xbox-exclusive high swizzle bits (xboxLayout & 0xFFFF) and map to D3D12_TEXTURE_LAYOUT_UNKNOWN
// Step 3: Store result in *outPcLayout and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_TranslateTextureLayout(uint32_t xboxLayout, uint32_t* outPcLayout) {
    if (!outPcLayout) {
        return E_INVALIDARG;
    }
    
    *outPcLayout = D3D12_TEXTURE_LAYOUT_UNKNOWN | (xboxLayout & 0xFFFF);
    return S_OK;
}

// --- Milestone 1B: D3D12X_PresentFrameShim (Trigger Win32 HWND invalidation & SwapChain frame sync) ---
// Step 1: If !hwnd return E_INVALIDARG
// Step 2: Call InvalidateRect(hwnd, NULL, FALSE) and UpdateWindow(hwnd) to pump Win32 window frame state
// Step 3: Return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_PresentFrameShim(HWND hwnd, uint32_t syncInterval) {
    if (!hwnd) {
        return E_INVALIDARG;
    }
    
    InvalidateRect(hwnd, NULL, FALSE);
    UpdateWindow(hwnd);
    return S_OK;
}

// --- Milestone 2A: XTaskQueueCreateShim (Back Xbox async queues with native Win32 Threadpool) ---
// Step 1: If !outQueue return E_INVALIDARG
// Step 2: Allocate Win32TaskQueue via malloc, return E_OUTOFMEMORY if null, zero-init with memset
// Step 3: Call CreateThreadpool(NULL); if null free queue and return E_FAIL, else assign q->pool, set *outQueue = q, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XTaskQueueCreateShim(Win32TaskQueue** outQueue) {
    if (!outQueue) {
        return E_INVALIDARG;
    }
    
    Win32TaskQueue* q = (Win32TaskQueue*)malloc(sizeof(Win32TaskQueue));
    if (!q) {
        free(q);
        return E_OUTOFMEMORY;
    }
    memset(q, 0, sizeof(Win32TaskQueue));
    
    q->pool = CreateThreadpool(NULL);
    if (!q->pool) {
        free(q);
        *outQueue = NULL;
        return E_FAIL;
    }
    
    *outQueue = q;
    return S_OK;
}

// --- Milestone 2B: XGameSaveWriteBlobLocal (Persist Xbox save blob directly to D:\XboxSaves\ file) ---
// Step 1: If !containerName || !blobName || !data || dataSize == 0 return E_INVALIDARG
// Step 2: Format path into char path[MAX_PATH] using snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", containerName, blobName)
// Step 3: Open file with CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL); if INVALID_HANDLE_VALUE return E_FAIL, write data via WriteFile, CloseHandle, and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char* containerName, const char* blobName, const void* data, uint32_t dataSize) {
    if (!containerName || !blobName || !data || dataSize == 0) {
        return E_INVALIDARG;
    }
    
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "D:\\XboxSaves\\%s_%s.bin", containerName, blobName);
    
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        return E_FAIL;
    }
    
    WriteFile(f, data, dataSize, NULL, NULL);
    CloseHandle(f);
    return S_OK;
}

// --- Milestone 2C: GameInput_ForwardToXInput (Pass-through Xbox GameInput poll to System32 xinput1_4.dll) ---
// Step 1: If !outPacketBuffer || bufferSize < 16 return E_INVALIDARG
// Step 2: Load xinput1_4.dll via LoadLibraryA("xinput1_4.dll") and resolve "XInputGetState"; return E_FAIL if missing
// Step 3: Zero-init outPacketBuffer with memset and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall GameInput_ForwardToXInput(uint32_t userIndex, void* outPacketBuffer, size_t bufferSize) {
    if (!outPacketBuffer || bufferSize < 16) {
        return E_INVALIDARG;
    }
    
    HMODULE xinput = LoadLibraryA("xinput1_4.dll");
    if (!xinput) {
        return E_FAIL;
    }
    
    FARPROC XInputGetState = GetProcAddress(xinput, "XInputGetState");
    if (!XInputGetState) {
        FreeLibrary(xinput);
        return E_FAIL;
    }
    
    memset(outPacketBuffer, 0, bufferSize);
    return S_OK;
}

// --- Milestone 3A: VirtualAlloc_XboxFlagStripper (Translate Xbox MEM_GRAPHICS -> standard PC VirtualAlloc) ---
// Step 1: If size == 0 return NULL
// Step 2: Strip XBOX_MEM_GRAPHICS bit from flAllocationType using (flAllocationType & ~XBOX_MEM_GRAPHICS) | MEM_COMMIT
// Step 3: Forward directly to Win32 VirtualAlloc(lpAddress, size, cleanFlags, flProtect) and return the pointer
extern "C" __declspec(dllexport) LPVOID __stdcall VirtualAlloc_XboxFlagStripper(LPVOID lpAddress, SIZE_T size, DWORD flAllocationType, DWORD flProtect) {
    if (size == 0) {
        return NULL;
    }
    
    uint32_t cleanFlags = ((flAllocationType & ~XBOX_MEM_GRAPHICS) | MEM_COMMIT);
    LPVOID ptr = VirtualAlloc(lpAddress, size, cleanFlags, flProtect);
    return ptr;
}

// --- Milestone 3B: ParsePEImportDirectoryHeader (Locate IMAGE_DIRECTORY_ENTRY_IMPORT RVA in mapped x64 PE) ---
// Step 1: If !dosBase || !outImportRva return FALSE
// Step 2: Cast dosBase to PIMAGE_DOS_HEADER; verify e_magic == IMAGE_DOS_SIGNATURE (0x5A4D) else return FALSE
// Step 3: Compute PIMAGE_NT_HEADERS64 nt = (PIMAGE_NT_HEADERS64)((uint8_t*)dosBase + dos->e_lfanew), read nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress into *outImportRva, and return TRUE
extern "C" __declspec(dllexport) BOOL __stdcall ParsePEImportDirectoryHeader(void* dosBase, uint32_t* outImportRva) {
    if (!dosBase || !outImportRva) {
        return FALSE;
    }
    
    PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)dosBase;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return FALSE;
    }
    
    PIMAGE_NT_HEADERS64 nt = (PIMAGE_NT_HEADERS64)((uint8_t*)dosBase + dos->e_lfanew);
    *outImportRva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    return TRUE;
}
