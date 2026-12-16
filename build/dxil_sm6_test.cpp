#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_SanitizeShaderBlob(const void*, size_t, void**);

int main() {
    uint8_t validDxil[128] = {};
    uint32_t magic = 0x43425844, total = 64, chunks = 1, off0 = 36, tag = 0x4C495844, csize = 20, bcOff = 12, llvmMagic = 0xDEC04342;
    memcpy(validDxil + 0, &magic, 4); memcpy(validDxil + 24, &total, 4); memcpy(validDxil + 28, &chunks, 4); memcpy(validDxil + 32, &off0, 4);
    memcpy(validDxil + 36, &tag, 4); memcpy(validDxil + 40, &csize, 4); memcpy(validDxil + 52, &bcOff, 4); memcpy(validDxil + 56, &llvmMagic, 4);

    void* clean = nullptr;
    HRESULT hr1 = D3D12X_SanitizeShaderBlob(validDxil, sizeof(validDxil), &clean);
    if (clean) free(clean);

    uint32_t badMagic = 0xDEADBEEF;
    memcpy(validDxil + 56, &badMagic, 4);
    HRESULT hr2 = D3D12X_SanitizeShaderBlob(validDxil, sizeof(validDxil), &clean);

    printf("[1] Valid SM 6.x DXIL (LLVM 0xDEC04342) HR=0x%08lX | Corrupt DXIL Reject HR=0x%08lX\n", hr1, hr2);
    return 0;
}

