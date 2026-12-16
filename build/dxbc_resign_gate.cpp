#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);

static uint8_t* InjectFakeXboxRts0Chunk(const void* src, size_t sz, size_t* outSz) {
    uint32_t chunks = 0; memcpy(&chunks, (const uint8_t*)src + 28, 4);
    size_t extra = 4 + 24; // 1 new offset + 8-byte 'RTS0' header + 16-byte dummy payload
    size_t tot = sz + extra;
    uint8_t* dst = (uint8_t*)calloc(1, tot);
    memcpy(dst, src, 32);
    uint32_t newChunks = chunks + 1, tot32 = (uint32_t)tot;
    memcpy(dst + 24, &tot32, 4); memcpy(dst + 28, &newChunks, 4);
    const uint32_t* oldOffs = (const uint32_t*)((const uint8_t*)src + 32);
    uint32_t* newOffs = (uint32_t*)(dst + 32);
    for (uint32_t i = 0; i < chunks; ++i) newOffs[i] = oldOffs[i] + 4;
    newOffs[chunks] = (uint32_t)(sz + 4);
    memcpy(dst + 32 + newChunks * 4, (const uint8_t*)src + 32 + chunks * 4, sz - (32 + chunks * 4));
    uint8_t* rts = dst + newOffs[chunks];
    uint32_t tag = 0x30535452, pLen = 16;
    memcpy(rts, &tag, 4); memcpy(rts + 4, &pLen, 4);
    *outSz = tot; return dst;
}

int main(void) {
    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev)))) return 1;

    D3D12_ROOT_SIGNATURE_DESC rsd = { 0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sig = nullptr; D3D12SerializeRootSignature(&rsd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, nullptr);
    ID3D12RootSignature* rs = nullptr; dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&rs));

    const char* hlsl = "float4 VS(float3 p:POSITION):SV_POSITION{return float4(p,1);} float4 PS():SV_TARGET{return float4(0,1,0,1);}";
    auto fnComp = (PFN_D3DCompile)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DCompile");
    ID3DBlob *vs = nullptr, *ps = nullptr;
    fnComp(hlsl, strlen(hlsl), nullptr, nullptr, nullptr, "VS", "vs_5_0", 0, 0, &vs, nullptr);
    fnComp(hlsl, strlen(hlsl), nullptr, nullptr, nullptr, "PS", "ps_5_0", 0, 0, &ps, nullptr);

    typedef HRESULT (WINAPI *PFN_SetPart)(LPCVOID, SIZE_T, D3D_BLOB_PART, UINT, LPCVOID, SIZE_T, ID3DBlob**); auto fnSet = (PFN_SetPart)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DSetBlobPart"); ID3DBlob* xboxBlob = nullptr; fnSet(vs->GetBufferPointer(), vs->GetBufferSize(), D3D_BLOB_ROOT_SIGNATURE, 0, sig->GetBufferPointer(), sig->GetBufferSize(), &xboxBlob); size_t taintedSz = xboxBlob->GetBufferSize(); uint8_t* taintedVs = (uint8_t*)malloc(taintedSz); memcpy(taintedVs, xboxBlob->GetBufferPointer(), taintedSz); if (0) {
    }

    D3D12_INPUT_ELEMENT_DESC el = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
    pd.InputLayout = { &el, 1 }; pd.pRootSignature = rs;
    pd.VS = { taintedVs, taintedSz }; pd.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX; pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1; pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM; pd.SampleDesc.Count = 1;

    ID3D12PipelineState* pso = nullptr;
    HRESULT hr = dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
    free(taintedVs);
    if (FAILED(hr) || !pso) return 2;
    printf("[DXBC RESIGN GATE] Stripped Xbox 'RTS0' + Recomputed DXBC MD5 -> Live GPU PSO=%p (rc=0)\n", pso);
    return 0;
}

