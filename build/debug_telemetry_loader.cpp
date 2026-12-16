#include <windows.h>
#include <stdint.h>
#include <stdio.h>

int main(int argc, char** argv) {
    const char* targetExe = (argc > 1) ? argv[1] : "D:\\axiom-proof\\build\\unseen_aaa_probe.exe";
    STARTUPINFOA si = {0};
    si.cb = sizeof(STARTUPINFOA);
    PROCESS_INFORMATION pi = {0};

    printf("[telemetry-loader] Launching %s under Win32 Debug Telemetry Loop...\n", targetExe);
    if (!CreateProcessA(targetExe, NULL, NULL, NULL, FALSE, DEBUG_ONLY_THIS_PROCESS, NULL, "D:\\axiom-proof\\build", &si, &pi)) {
        printf("[telemetry-loader] CreateProcessA failed: %lu\n", GetLastError());
        return 1;
    }

    DEBUG_EVENT dbg = {0};
    bool running = true;
    uint32_t dllLoadCount = 0;

    while (running && WaitForDebugEvent(&dbg, INFINITE)) {
        DWORD continueStatus = DBG_CONTINUE;

        switch (dbg.dwDebugEventCode) {
            case LOAD_DLL_DEBUG_EVENT: {
                ++dllLoadCount;
                if (dbg.u.LoadDll.hFile) CloseHandle(dbg.u.LoadDll.hFile);
                break;
            }
            case OUTPUT_DEBUG_STRING_EVENT: {
                char msg[512] = {0};
                SIZE_T len = dbg.u.DebugString.nDebugStringLength;
                if (len >= sizeof(msg)) len = sizeof(msg) - 1;
                ReadProcessMemory(pi.hProcess, dbg.u.DebugString.lpDebugStringData, msg, len, NULL);
                printf("[shim-trace] %s", msg);
                break;
            }
            case EXCEPTION_DEBUG_EVENT: {
                DWORD code = dbg.u.Exception.ExceptionRecord.ExceptionCode;
                void* addr = dbg.u.Exception.ExceptionRecord.ExceptionAddress;
                if (code != EXCEPTION_BREAKPOINT && code != 0x4000001F) {
                    printf("[CRASH-CAUGHT] Exception 0x%08lX at RIP=%p (FirstChance=%lu)\n",
                           code, addr, dbg.u.Exception.dwFirstChance);
                    FILE* f = fopen("D:\\axiom_crash_report.txt", "w");
                    if (f) {
                        fprintf(f, "TARGET=%s\nEXCEPTION=0x%08lX\nRIP=%p\n", targetExe, code, addr);
                        fclose(f);
                    }
                    continueStatus = DBG_EXCEPTION_NOT_HANDLED;
                }
                break;
            }
            case EXIT_PROCESS_DEBUG_EVENT: {
                printf("[telemetry-loader] Process exited cleanly (Code=%lu | DLLs Loaded=%u)\n",
                       dbg.u.ExitProcess.dwExitCode, dllLoadCount);
                running = false;
                break;
            }
            default:
                break;
        }
        ContinueDebugEvent(dbg.dwProcessId, dbg.dwThreadId, continueStatus);
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 0;
}
