#include "d3d12_xs.h"
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (__stdcall *PFN_DxcCreateInstance)(REFCLSID, REFIID, LPVOID*);
typedef HRESULT (WINAPI *PFN_D3DSetBlobPart)(LPCVOID, SIZE_T, D3D_BLOB_PART, UINT, LPCVOID, SIZE_T, ID3DBlob**);

struct DxcBuffer { LPCVOID Ptr; SIZE_T Size; UINT Encoding; };
struct IDxcBlob : public IUnknown { virtual LPVOID STDMETHODCALLTYPE GetBufferPointer() = 0; virtual SIZE_T STDMETHODCALLTYPE GetBufferSize() = 0; };
struct IDxcResult : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetStatus(HRESULT*) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResult(IDxcBlob**) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetOutput(UINT, REFIID, void**, IDxcBlob**) = 0;
    virtual UINT32  STDMETHODCALLTYPE GetNumOutputs() = 0;
    virtual UINT    STDMETHODCALLTYPE GetOutputByIndex(UINT32) = 0;
    virtual BOOL    STDMETHODCALLTYPE HasOutput(UINT) = 0;
};
struct IDxcCompiler3 : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE Compile(const DxcBuffer*, LPCWSTR*, UINT32, IUnknown*, REFIID, LPVOID*) = 0;
};

static bool HasFourCC(const uint8_t* buf, size_t sz, uint32_t fourCC) { (void)sz;
    uint32_t chunks = 0; memcpy(&chunks, buf + 28, 4);
    const uint32_t* offs = (const uint32_t*)(buf + 32);
    for (uint32_t i = 0; i < chunks; ++i) { uint32_t tag = 0; memcpy(&tag, buf + offs[i], 4); if (tag == fourCC) return true; }
    return false;
}

int main(void) {
    // 1. Negative contract checks
    void* outPtr = nullptr; SIZE_T outSz = 0;
    if (AxiomGdk_SanitizeShaderContainer(nullptr, 64, &outPtr, &outSz) != E_INVALIDARG) return 1;
    if (AxiomGdk_SanitizeShaderContainer("BAD", 3, &outPtr, &outSz) != E_INVALIDARG) return 2;

    // 2. Load dxcompiler.dll & compile real Shader Model 6.0 (vs_6_0) DXIL shader
    HMODULE hDxc = LoadLibraryA("C:\\Windows\\System32\\Microsoft-Edge-WebView\\dxcompiler.dll");
    auto fnDxc = hDxc ? (PFN_DxcCreateInstance)GetProcAddress(hDxc, "DxcCreateInstance") : nullptr;
    if (!fnDxc) return 3;

    const CLSID CLSID_DxcCompiler = { 0x73e22d93, 0xe6ce, 0x47f3, { 0xb5, 0xbf, 0xf0, 0x66, 0x4f, 0x39, 0xc1, 0xb0 } };
    const IID   IID_IDxcCompiler3   = { 0x228b4687, 0x5a6a, 0x4730, { 0x90, 0x0c, 0x97, 0x02, 0xb2, 0x20, 0x3f, 0x54 } };
    const IID   IID_IDxcResult      = { 0x58346cda, 0xdde7, 0x4497, { 0x94, 0x61, 0x6f, 0x87, 0xaf, 0x5e, 0x06, 0x59 } };

    IDxcCompiler3* comp = nullptr;
    if (FAILED(fnDxc(CLSID_DxcCompiler, IID_IDxcCompiler3, (void**)&comp)) || !comp) return 4;

    const char* hlsl = "float4 main(float3 p : POSITION) : SV_Position { return float4(p, 1.0f); }";
    DxcBuffer src = { hlsl, strlen(hlsl), 0 };
    LPCWSTR args[] = { L"-E", L"main", L"-T", L"vs_6_0" };
    IDxcResult* res = nullptr; HRESULT st = E_FAIL;
    if (FAILED(comp->Compile(&src, args, 4, nullptr, IID_IDxcResult, (void**)&res)) || !res) return 5;
    res->GetStatus(&st);
    IDxcBlob* dxilBlob = nullptr;
    if (FAILED(st) || FAILED(res->GetResult(&dxilBlob)) || !dxilBlob) return 6;

    // 3. Inject an Xbox RTS0 root-signature chunk into the SM 6.0 DXIL container
    D3D12_ROOT_SIGNATURE_DESC rsd = { 0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sig = nullptr; D3D12SerializeRootSignature(&rsd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, nullptr);
    auto fnSetPart = (PFN_D3DSetBlobPart)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DSetBlobPart");
    ID3DBlob* xboxDxil = nullptr;
    if (!fnSetPart || FAILED(fnSetPart(dxilBlob->GetBufferPointer(), dxilBlob->GetBufferSize(), D3D_BLOB_ROOT_SIGNATURE, 0, sig->GetBufferPointer(), sig->GetBufferSize(), &xboxDxil))) return 7;
    if (!HasFourCC((const uint8_t*)xboxDxil->GetBufferPointer(), xboxDxil->GetBufferSize(), 0x30535452)) return 8;

    // 4. Sanitize SM 6.0 DXIL container via AxiomGdk_SanitizeShaderContainer: verify RTS0 stripped & DXIL preserved
    if (FAILED(AxiomGdk_SanitizeShaderContainer(xboxDxil->GetBufferPointer(), xboxDxil->GetBufferSize(), &outPtr, &outSz)) || !outPtr) return 9;
    if (HasFourCC((const uint8_t*)outPtr, outSz, 0x30535452)) return 10;
    if (!HasFourCC((const uint8_t*)outPtr, outSz, 0x4C495844)) return 11; // 'DXIL' must remain intact

    free(outPtr);
    printf("[PHASE B DXIL SM6 GATE] Compiled vs_6_0 DXIL (%zu B) -> Stripped RTS0 -> Clean DXIL (%zu B, rc=0)\n", xboxDxil->GetBufferSize(), outSz);
    return 0;
}


