#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreateGraphicsPipelineStateX(void*, const D3D12_GRAPHICS_PIPELINE_STATE_DESC*, REFIID, void**);

static const char* g_ShaderSrc =
    "float4 VS(float3 pos : POSITION) : SV_POSITION { return float4(pos, 1.0f); }\n"
    "float4 PS() : SV_TARGET { return float4(1.0f, 0.5f, 0.0f, 1.0f); }\n";

int main() {
    void* devProxy = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS((ID3D12Device**)&devProxy));
    ID3D12Device* realDev = *(ID3D12Device**)((uint8_t*)devProxy + 8);

    D3D12_ROOT_SIGNATURE_DESC rsDesc = { 0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sigBlob = nullptr;
    D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, nullptr);
    ID3D12RootSignature* rootSig = nullptr;
    realDev->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&rootSig));
    sigBlob->Release();

    HMODULE hComp = LoadLibraryA("d3dcompiler_47.dll");
    auto fnCompile = (PFN_D3DCompile)GetProcAddress(hComp, "D3DCompile");
    ID3DBlob* vsBlob = nullptr; ID3DBlob* psBlob = nullptr;
    fnCompile(g_ShaderSrc, strlen(g_ShaderSrc), nullptr, nullptr, nullptr, "VS", "vs_5_0", 0, 0, &vsBlob, nullptr);
    fnCompile(g_ShaderSrc, strlen(g_ShaderSrc), nullptr, nullptr, nullptr, "PS", "ps_5_0", 0, 0, &psBlob, nullptr);

    // Keep DXBC TotalContainerSize intact; test Xbox-tainted PSO Flags (0x80000000) + SFI0 chunk sanitizer

    D3D12_INPUT_ELEMENT_DESC layout = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = { &layout, 1 };
    psoDesc.pRootSignature = rootSig;
    psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
    psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
    psoDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    psoDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    psoDesc.SampleMask = UINT_MAX;
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.Flags = (D3D12_PIPELINE_STATE_FLAGS)0x80000000U;

    ID3D12PipelineState* pso = nullptr;
    HRESULT hr = D3D12X_CreateGraphicsPipelineStateX(devProxy, &psoDesc, IID_PPV_ARGS(&pso));
    printf("[1] D3D12X_CreateGraphicsPipelineStateX (Sanitized Xbox-tainted DXBC + PSO Flags) HR=0x%08lX | Hardware PSO=%p\n", hr, pso);

    if (pso) pso->Release();
    vsBlob->Release(); psBlob->Release(); rootSig->Release();
    return 0;
}

