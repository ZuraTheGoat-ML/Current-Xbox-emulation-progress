#include <windows.h>
#include <stdio.h>
#include <string.h>

static void InjectDll(HANDLE hProc, const char* path) {
    size_t len = strlen(path) + 1;
    void* mem = VirtualAllocEx(hProc, NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!mem) return;
    WriteProcessMemory(hProc, mem, path, len, NULL);
    HANDLE t = CreateRemoteThread(hProc, NULL, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"), mem, 0, NULL);
    if (t) { WaitForSingleObject(t, INFINITE); CloseHandle(t); }
}

int main(int argc, char** argv) {
    char dir[MAX_PATH] = {};
    GetModuleFileNameA(NULL, dir, MAX_PATH);
    char* slash = strrchr(dir, '\\');
    if (slash) *slash = '\0';

    char defaultExe[MAX_PATH], d3dPath[MAX_PATH], winrtPath[MAX_PATH], hookPath[MAX_PATH];
    sprintf_s(defaultExe, "%s\\axiom_textured_cube.exe", dir);
    sprintf_s(d3dPath,    "%s\\d3d12_x.dll", dir);
    sprintf_s(winrtPath,  "%s\\winrt_input_bridge.dll", dir);
    sprintf_s(hookPath,   "%s\\axiom_iat_hook.dll", dir);

    const char* targetExe = (argc > 1) ? argv[1] : defaultExe;
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessA(targetExe, NULL, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, dir, &si, &pi)) {
        printf("[loader.exe] CreateProcessA failed: %lu\n", GetLastError());
        return 1;
    }

    InjectDll(pi.hProcess, d3dPath);
    InjectDll(pi.hProcess, winrtPath);
    InjectDll(pi.hProcess, hookPath);

    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD ec = 0;
    GetExitCodeProcess(pi.hProcess, &ec);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)ec;
}
