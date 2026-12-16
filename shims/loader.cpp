#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// ============================================================================
// AXIOM-1.3B Stage 4: Windows PE Loader & Suspended DLL Shim Injector
// Redirects Xbox GameCore imports (d3d12_x.dll / xgameruntime.dll) at launch
// ============================================================================

typedef struct LoaderSession {
    HANDLE hProcess;
    HANDLE hMainThread;
    DWORD pid;
} LoaderSession;

// --- 1. LaunchSuspendedTarget: Start target x86-64 executable with CREATE_SUSPENDED before main() runs ---
// Step 1: If !exePath || !outSession return FALSE
// Step 2: Zero-init STARTUPINFOA (cb = sizeof(STARTUPINFOA)), PROCESS_INFORMATION, and *outSession via memset
// Step 3: Call CreateProcessA(exePath, NULL, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, NULL, &si, &pi); if TRUE copy pi.hProcess, pi.hThread, pi.dwProcessId into outSession and return TRUE, else return FALSE
extern "C" __declspec(dllexport) BOOL __stdcall LaunchSuspendedTarget(const char* exePath, LoaderSession* outSession) {
    if (!exePath || !outSession) return FALSE;
    
    memset(&outSession->hProcess, 0, sizeof(HANDLE));
    memset(&outSession->hMainThread, 0, sizeof(HANDLE));
    outSession->pid = 0;
    
    STARTUPINFOA si = {0};
    si.cb = sizeof(STARTUPINFOA);
    PROCESS_INFORMATION pi = {0};
    if (!CreateProcessA(exePath, NULL, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return FALSE;
    
    outSession->hProcess = pi.hProcess;
    outSession->pid = pi.dwProcessId;
    outSession->hMainThread = pi.hThread;
    
    return TRUE;
}

// --- 2. InjectShimDllRemote: Allocate remote memory in suspended process and load custom shim DLL via LoadLibraryA ---
// Step 1: If !session || !session->hProcess || !dllPath return FALSE
// Step 2: Compute len = strlen(dllPath) + 1, call VirtualAllocEx(session->hProcess, NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE), and call WriteProcessMemory to copy dllPath
// Step 3: Create remote thread via CreateRemoteThread(session->hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"), remoteMem, 0, NULL), wait with WaitForSingleObject, close thread handle, and return TRUE
extern "C" __declspec(dllexport) BOOL __stdcall InjectShimDllRemote(LoaderSession* session, const char* dllPath) {
    if (!session || !dllPath) return FALSE;
    
    DWORD len = strlen(dllPath) + 1;
    void* remoteMem = VirtualAllocEx(session->hProcess, NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remoteMem) return FALSE;
    
    WriteProcessMemory(session->hProcess, remoteMem, dllPath, strlen(dllPath), NULL);
    
    HANDLE thread = CreateRemoteThread(session->hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"), remoteMem, 0, NULL);
    WaitForSingleObject(thread, INFINITE);
    
    CloseHandle(thread);
    
    return TRUE;
}

// --- 3. PatchPEImportEntry: Overwrite an Import Address Table (IAT) thunk pointer with our custom shim function ---
// Step 1: If !iatSlot || !newShimFn return FALSE
// Step 2: Call VirtualProtect(iatSlot, sizeof(void*), PAGE_READWRITE, &oldProtect); return FALSE if it fails
// Step 3: Write *iatSlot = newShimFn, restore protection with VirtualProtect(iatSlot, sizeof(void*), oldProtect, &oldProtect), and return TRUE
extern "C" __declspec(dllexport) BOOL __stdcall PatchPEImportEntry(void** iatSlot, void* newShimFn) {
    if (!iatSlot || !newShimFn) return FALSE;
    
    DWORD oldProtect = 0;
    if (!VirtualProtect(iatSlot, sizeof(void*), PAGE_READWRITE, &oldProtect)) return FALSE;
    
    *iatSlot = newShimFn;
    
    VirtualProtect(iatSlot, sizeof(void*), oldProtect, &oldProtect);
    
    return TRUE;
}

