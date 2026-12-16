#include <windows.h>
#include <stdio.h>
extern "C" HRESULT __stdcall XGameRuntimeInitialize(void);
extern "C" void    __stdcall XGameRuntimeUninitialize(void);
int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 1;
    HANDLE h = CreateFileW(L"D:\\Assets\\level1.pak", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 2;
    char buf[32] = {}; DWORD br = 0; ReadFile(h, buf, 18, &br, NULL); CloseHandle(h);
    XGameRuntimeUninitialize();
    printf("[PACKAGE FOLDER BOOT] Read '%s' (%lu B) from virtual Xbox D:\\Assets\\level1.pak (rc=0)\n", buf, br);
    return (br == 18) ? 0 : 3;
}
