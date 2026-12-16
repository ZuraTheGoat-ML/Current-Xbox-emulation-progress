#include <windows.h>
#include <winternl.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef NTSTATUS (NTAPI *PFN_NtQueryInformationProcess)(HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);

static bool IsXboxGdkDll(const char* name) {
    const char* kTargets[] = {
        "xgameruntime.dll", "d3d12.dll", "d3d12_x.dll", "d3d12_xs.dll",
        "gameinput.dll", "xaudio2_9.dll", "xaudio2_9redist.dll",
        "dstorage.dll", "dstorage_x.dll", "dstorage_xs.dll",
        "kernelx.dll", "xuser.dll", "xsapi.dll"
    };
    for (size_t i = 0; i < sizeof(kTargets) / sizeof(kTargets[0]); ++i) {
        if (_stricmp(name, kTargets[i]) == 0) return true;
    }
    return false;
}

extern "C" bool Axiom_ResolveTargetPackage(const char*, char*, char*);
int main(int argc, char** argv) {
    if (argc < 2) { printf("Usage: axiom_run.exe <GameFolder | MicrosoftGame.config | target.exe | package.msixvc> [args...]\n"); return 1; } char targetExe[MAX_PATH] = {}, workDir[MAX_PATH] = {}; if (!Axiom_ResolveTargetPackage(argv[1], targetExe, workDir)) return 2; FILE* mf = nullptr; if (fopen_s(&mf, "D:\\axiom-proof\\out\\vfs_mount_dir.txt", "wb") == 0 && mf) { fwrite(workDir, 1, strlen(workDir), mf); fclose(mf); }

    char runtimePath[MAX_PATH] = {};
    GetModuleFileNameA(NULL, runtimePath, MAX_PATH);
    char* lastSlash = strrchr(runtimePath, '\\');
    if (lastSlash) strcpy_s(lastSlash + 1, MAX_PATH - (lastSlash + 1 - runtimePath), "axiom_gdk_runtime.dll");
    else strcpy_s(runtimePath, "axiom_gdk_runtime.dll");

    HMODULE hLocalRt = LoadLibraryExA(runtimePath, NULL, DONT_RESOLVE_DLL_REFERENCES);
    if (!hLocalRt) { printf("[AXIOM-RUN] Missing runtime DLL: %s\n", runtimePath); return 2; }

    char cmdLine[2048] = {};
    sprintf_s(cmdLine, "\"%s\"", targetExe);
    for (int i = 2; i < argc; ++i) { strcat_s(cmdLine, " "); strcat_s(cmdLine, argv[i]); }

    

    STARTUPINFOA si = {}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessA(nullptr, cmdLine, nullptr, nullptr, FALSE, CREATE_SUSPENDED | DEBUG_ONLY_THIS_PROCESS, nullptr, workDir, &si, &pi)) {
        printf("[AXIOM-RUN] CreateProcessA failed (err=%lu)\n", GetLastError());
        return 3;
    }

    auto fnNtQ = (PFN_NtQueryInformationProcess)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtQueryInformationProcess");
    PROCESS_BASIC_INFORMATION pbi = {};
    if (!fnNtQ || fnNtQ(pi.hProcess, ProcessBasicInformation, &pbi, sizeof(pbi), nullptr) != 0) {
        TerminateProcess(pi.hProcess, 1); return 4;
    }

    uintptr_t imgBase = 0;
    ReadProcessMemory(pi.hProcess, (uint8_t*)pbi.PebBaseAddress + 0x10, &imgBase, sizeof(imgBase), nullptr);
    IMAGE_DOS_HEADER dos = {}; ReadProcessMemory(pi.hProcess, (void*)imgBase, &dos, sizeof(dos), nullptr);
    IMAGE_NT_HEADERS64 nt = {}; ReadProcessMemory(pi.hProcess, (void*)(imgBase + dos.e_lfanew), &nt, sizeof(nt), nullptr);

    uint8_t* remPage = (uint8_t*)VirtualAllocEx(pi.hProcess, (void*)(imgBase + 0x100000), 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remPage) remPage = (uint8_t*)VirtualAllocEx(pi.hProcess, nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    WriteProcessMemory(pi.hProcess, remPage, runtimePath, strlen(runtimePath) + 1, nullptr);

    char kStubExp[32] = {}; memcpy(kStubExp + 2, "AxiomGdk_UnimplementedStub", 27);
    WriteProcessMemory(pi.hProcess, remPage + 260, kStubExp, sizeof(kStubExp), nullptr);
    char kVfsExp[32] = {}; memcpy(kVfsExp + 2, "AxiomGdk_CreateFileW", 21);
    WriteProcessMemory(pi.hProcess, remPage + 320, kVfsExp, sizeof(kVfsExp), nullptr);

    DWORD newNameRva = (DWORD)((uintptr_t)remPage - imgBase);
    uint64_t stubHintRva = (uint64_t)((uintptr_t)(remPage + 260) - imgBase);
    uint64_t vfsHintRva  = (uint64_t)((uintptr_t)(remPage + 320) - imgBase);

    FILE* repFp = nullptr;
    fopen_s(&repFp, "D:\\axiom-proof\\out\\missing_imports_report.txt", "w");

    DWORD impRva = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    uint32_t redirectedDlls = 0, resolvedSyms = 0, autoStubbedSyms = 0;

    for (size_t idx = 0; impRva != 0; ++idx) {
        void* descAddr = (void*)(imgBase + impRva + idx * sizeof(IMAGE_IMPORT_DESCRIPTOR));
        IMAGE_IMPORT_DESCRIPTOR desc = {};
        ReadProcessMemory(pi.hProcess, descAddr, &desc, sizeof(desc), nullptr);
        if (desc.Name == 0) break;

        char dllName[128] = {};
        ReadProcessMemory(pi.hProcess, (void*)(imgBase + desc.Name), dllName, sizeof(dllName) - 1, nullptr);
        bool isK32 = (_stricmp(dllName, "kernel32.dll") == 0);
        if (IsXboxGdkDll(dllName)) { (void)isK32; (void)vfsHintRva;
            DWORD thunkRva = desc.OriginalFirstThunk ? desc.OriginalFirstThunk : desc.FirstThunk;
            uint32_t k32VfsHits = 0;
            for (size_t t = 0; ; ++t) {
                IMAGE_THUNK_DATA64 th = {};
                ReadProcessMemory(pi.hProcess, (void*)(imgBase + thunkRva + t * 8), &th, 8, nullptr);
                if (th.u1.AddressOfData == 0) break;
                if ((th.u1.Ordinal & IMAGE_ORDINAL_FLAG64) == 0) {
                    char fnName[128] = {};
                    ReadProcessMemory(pi.hProcess, (void*)(imgBase + th.u1.AddressOfData + 2), fnName, sizeof(fnName) - 1, nullptr);
                    if (isK32) {
                        if (strcmp(fnName, "CreateFileW") == 0) {
                            void* intSlot = (void*)(imgBase + thunkRva + t * 8);
                            void* iatSlot = (void*)(imgBase + desc.FirstThunk + t * 8);
                            DWORD op = 0;
                            VirtualProtectEx(pi.hProcess, intSlot, 8, PAGE_READWRITE, &op);
                            WriteProcessMemory(pi.hProcess, intSlot, &vfsHintRva, 8, nullptr);
                            VirtualProtectEx(pi.hProcess, iatSlot, 8, PAGE_READWRITE, &op);
                            WriteProcessMemory(pi.hProcess, iatSlot, &vfsHintRva, 8, nullptr);
                            ++k32VfsHits; ++resolvedSyms;
                        }
                        continue;
                    }
                    if (GetProcAddress(hLocalRt, fnName)) {
                        ++resolvedSyms;
                    } else {
                        ++autoStubbedSyms;
                        printf("[AXIOM-RUN][AUTO-STUB -> E_NOTIMPL] %s!%s\n", dllName, fnName);
                        if (repFp) fprintf(repFp, "%s!%s\n", dllName, fnName);
                        void* intSlot = (void*)(imgBase + thunkRva + t * 8);
                        void* iatSlot = (void*)(imgBase + desc.FirstThunk + t * 8);
                        DWORD op = 0;
                        VirtualProtectEx(pi.hProcess, intSlot, 8, PAGE_READWRITE, &op);
                        WriteProcessMemory(pi.hProcess, intSlot, &stubHintRva, 8, nullptr);
                        VirtualProtectEx(pi.hProcess, iatSlot, 8, PAGE_READWRITE, &op);
                        WriteProcessMemory(pi.hProcess, iatSlot, &stubHintRva, 8, nullptr);
                    }
                }
            }
            if (!isK32 || k32VfsHits > 0) {
                desc.Name = newNameRva;
                DWORD oldProt = 0;
                VirtualProtectEx(pi.hProcess, descAddr, sizeof(desc), PAGE_READWRITE, &oldProt);
                WriteProcessMemory(pi.hProcess, descAddr, &desc, sizeof(desc), nullptr);
                VirtualProtectEx(pi.hProcess, descAddr, sizeof(desc), oldProt, &oldProt);
                ++redirectedDlls;
            }
        }
    }
    if (repFp) fclose(repFp);

    printf("[AXIOM-RUN] Booting target (%u DLLs | %u resolved | %u auto-stubbed)\n", redirectedDlls, resolvedSyms, autoStubbedSyms);
    ResumeThread(pi.hThread);

    DWORD exitCode = 0;
    DEBUG_EVENT dbg = {};
    while (WaitForDebugEvent(&dbg, INFINITE)) {
        DWORD contStatus = DBG_CONTINUE;
        if (dbg.dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
            const EXCEPTION_RECORD& er = dbg.u.Exception.ExceptionRecord;
            if (er.ExceptionCode != EXCEPTION_BREAKPOINT && er.ExceptionCode != 0x4000001F) {
                printf("[AXIOM-RUN][FAULT] Code=0x%08lX Addr=0x%p (ImageRVA=0x%llX)\n",
                       er.ExceptionCode, er.ExceptionAddress, (unsigned long long)((uintptr_t)er.ExceptionAddress - imgBase));
                FILE* cf = nullptr;
                if (fopen_s(&cf, "D:\\axiom-proof\\out\\crash_telemetry.txt", "w") == 0 && cf) {
                    fprintf(cf, "ExceptionCode=0x%08lX\nFaultAddr=0x%p\nImageRVA=0x%llX\n",
                            er.ExceptionCode, er.ExceptionAddress, (unsigned long long)((uintptr_t)er.ExceptionAddress - imgBase));
                    fclose(cf);
                }
                contStatus = DBG_EXCEPTION_NOT_HANDLED;
            }
        } else if (dbg.dwDebugEventCode == EXIT_PROCESS_DEBUG_EVENT) {
            exitCode = dbg.u.ExitProcess.dwExitCode;
            ContinueDebugEvent(dbg.dwProcessId, dbg.dwThreadId, contStatus);
            break;
        }
        ContinueDebugEvent(dbg.dwProcessId, dbg.dwThreadId, contStatus);
    }

    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    FreeLibrary(hLocalRt);
    return (int)exitCode;
}


