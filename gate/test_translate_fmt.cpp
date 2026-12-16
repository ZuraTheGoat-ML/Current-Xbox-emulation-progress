#include <windows.h>
#include <stdint.h>

// Translate a supported Xbox GameCore texture format code
// into its corresponding desktop PC DXGI_FORMAT value.
// Step 1: Check whether outPcFormat is NULL. If so, return E_INVALIDARG.
// Step 2: Set *outPcFormat to zero.
// Step 3: If xboxFormat is 0x00000047, set output to 71 and return S_OK.
// Step 4: If xboxFormat is 0x0000004D, set output to 77 and return S_OK.
// Step 5: If xboxFormat is 0x00000062, set output to 98 and return S_OK.
// Step 6: If xboxFormat is 0x0000001C, set output to 28 and return S_OK.
// Step 7: For every other value, return E_NOTIMPL.

extern "C" __declspec(dllexport)
HRESULT __stdcall D3D12X_TranslateTextureFormat(
    uint32_t xboxFormat,
    uint32_t* outPcFormat
) {
    if (outPcFormat == nullptr) return E_INVALIDARG;
    *outPcFormat = 0;

    switch (xboxFormat) {
        case 0x00000047: // DXGI_FORMAT_BC1_UNORM
            *outPcFormat = DXGI_FORMAT_BC1_UNORM;
            return S_OK;
        case 0x0000004D: // DXGI_FORMAT_BC2_UNORM
            *outPcFormat = DXGI_FORMAT_BC2_UNORM;
            return S_OK;
        case 0x00000
}

#include <stdio.h>
int main(void) {
    uint32_t fmt = 999;
    if (D3D12X_TranslateTextureFormat(0x1C, NULL) != E_INVALIDARG) return 1;
    if (D3D12X_TranslateTextureFormat(0x47, &fmt) != S_OK || fmt != 71) return 2;
    if (D3D12X_TranslateTextureFormat(0x4D, &fmt) != S_OK || fmt != 77) return 3;
    if (D3D12X_TranslateTextureFormat(0x62, &fmt) != S_OK || fmt != 98) return 4;
    if (D3D12X_TranslateTextureFormat(0x1C, &fmt) != S_OK || fmt != 28) return 5;
    fmt = 999;
    if (D3D12X_TranslateTextureFormat(0xDEADBEEF, &fmt) != E_NOTIMPL || fmt != 0) return 6;
    printf("[PASS] D3D12X_TranslateTextureFormat verified (rc=0)\n");
    return 0;
}
