#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef NTSTATUS (NTAPI *PFN_NtQueryInformationProcess)(HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);

int main(void) {
    STARTUPINFOA si = {}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    char cmdLine[] = "\"D:\\axiom-proof\\out\\bin\\mock_xbox_retail_title.exe\"";
    if (!CreateProcessA(nullptr, cmdLine, nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, "D:\\axiom-proof\\out\\bin", &si, &pi)) return 1;

    auto fnNtQ = (PFN_NtQueryInformationProcess)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
    PROCESS_BASIC_INFORMATION pbi = {};
    if (!fnNtQ || fnNtQ(pi.hProcess, ProcessBasicInformation, &pbi, sizeof(pbi), nullptr) != 0) { TerminateProcess(pi.hProcess, 1); return 2; }

    uintptr_t imgBase = 0;
    ReadProcessMemory(pi.hProcess, (uint8_t*)pbi.PebBaseAddress + 0x10, &imgBase, sizeof(imgBase), nullptr);

    IMAGE_DOS_HEADER dos = {}; ReadProcessMemory(pi.hProcess, (void*)imgBase, &dos, sizeof(dos), nullptr);
    IMAGE_NT_HEADERS64 nt = {}; ReadProcessMemory(pi.hProcess, (void*)(imgBase + dos.e_lfanew), &nt, sizeof(nt), nullptr);

    // Allocate remote string near image base (within 2GB RVA range) & redirect Xbox DLL import descriptors
    const char* targetDll = "axiom_gdk_runtime.dll";
    void* remStr = VirtualAllocEx(pi.hProcess, (void*)(imgBase + 0x100000), 64, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remStr) remStr = VirtualAllocEx(pi.hProcess, nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    WriteProcessMemory(pi.hProcess, remStr, targetDll, strlen(targetDll) + 1, nullptr);
    DWORD newNameRva = (DWORD)((uintptr_t)remStr - imgBase);

    DWORD impRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    uint32_t redirectedDlls = 0;
    for (size_t idx = 0; ; ++idx) {
        void* descAddr = (void*)(imgBase + impRva + idx * sizeof(IMAGE_IMPORT_DESCRIPTOR));
        IMAGE_IMPORT_DESCRIPTOR desc = {};
        ReadProcessMemory(pi.hProcess, descAddr, &desc, sizeof(desc), nullptr);
        if (desc.Name == 0) break;
        char dllName[128] = {};
        ReadProcessMemory(pi.hProcess, (void*)(imgBase + desc.Name), dllName, sizeof(dllName) - 1, nullptr);
        if (_stricmp(dllName, "xgameruntime.dll") == 0 || _stricmp(dllName, "d3d12_x.dll") == 0) {
            desc.Name = newNameRva;
            DWORD oldProt = 0;
            VirtualProtectEx(pi.hProcess, descAddr, sizeof(desc), PAGE_READWRITE, &oldProt);
            WriteProcessMemory(pi.hProcess, descAddr, &desc, sizeof(desc), nullptr);
            VirtualProtectEx(pi.hProcess, descAddr, sizeof(desc), oldProt, &oldProt);
            ++redirectedDlls;
        }
    }

    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, 5000);
    DWORD exitCode = 999; GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    if (redirectedDlls != 2 || exitCode != 0) return 3;

    printf("[PE IAT BOOT GATE] Redirected %u Xbox PE Import Descriptors -> axiom_gdk_runtime.dll | mock_xbox_retail_title.exe booted (rc=0)\n", redirectedDlls);
    return 0;
}
