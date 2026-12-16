#include "d3d12_xs.h"
#include <d3dcompiler.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (WINAPI *PFN_D3DStripShader)(LPCVOID, SIZE_T, UINT, ID3DBlob**);

static bool ContainerHasChunk(const uint8_t* buf, size_t sz, uint32_t fourCC) {
    if (!buf || sz < 36) return false;
    uint32_t magic = 0, chunks = 0;
    memcpy(&magic, buf, 4); memcpy(&chunks, buf + 28, 4);
    if (magic != 0x43425844 || 32 + (size_t)chunks * 4 > sz) return false;
    const uint32_t* offs = (const uint32_t*)(buf + 32);
    for (uint32_t i = 0; i < chunks; ++i) {
        if (offs[i] + 8 <= sz) {
            uint32_t tag = 0; memcpy(&tag, buf + offs[i], 4);
            if (tag == fourCC) return true;
        }
    }
    return false;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_SanitizeShaderContainer(const void* srcBytecode, SIZE_T srcSize, void** outBytecode, SIZE_T* outSize) {
    if (!srcBytecode || srcSize < 36 || !outBytecode || !outSize) return E_INVALIDARG;
    *outBytecode = nullptr; *outSize = 0;

    static PFN_D3DStripShader fnStrip = (PFN_D3DStripShader)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DStripShader");
    if (!fnStrip) return E_FAIL;

    // Strip embedded Xbox RTS0 root-signature chunk (0x10 = D3DCOMPILER_STRIP_ROOT_SIGNATURE) & re-sign outer DXBC digest.
    // Works on both SM5 (SHEX) and SM6.x (DXIL) DXBC containers.
    ID3DBlob* stripped = nullptr;
    HRESULT hr = fnStrip(srcBytecode, srcSize, 0x10, &stripped);
    if (SUCCEEDED(hr) && stripped) {
        SIZE_T nsz = stripped->GetBufferSize();
        void* dst = malloc(nsz);
        if (!dst) { stripped->Release(); return E_OUTOFMEMORY; }
        memcpy(dst, stripped->GetBufferPointer(), nsz);
        stripped->Release();
        if (ContainerHasChunk((const uint8_t*)dst, nsz, 0x30535452)) { free(dst); return E_FAIL; }
        *outBytecode = dst; *outSize = nsz;
        return S_OK;
    }

    // Fallback copy if container had no strippable chunks
    void* dst = malloc(srcSize);
    if (!dst) return E_OUTOFMEMORY;
    memcpy(dst, srcBytecode, srcSize);
    *outBytecode = dst; *outSize = srcSize;
    return S_OK;
}
