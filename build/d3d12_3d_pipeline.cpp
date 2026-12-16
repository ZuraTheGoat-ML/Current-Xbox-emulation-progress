#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct Vertex3D {
    float pos[3];
    float color[4];
} Vertex3D;

typedef struct Pipeline3DState {
    ID3D12RootSignature* rootSignature;
    ID3D12PipelineState* pso;
    ID3D12Resource* vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vbView;
} Pipeline3DState;

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);

static const char* g_HlslSource = R"(
cbuffer TransformCB : register(b0) {
    float angle;
    float offsetX;
    float offsetY;
    float scale;
};
struct VSIn { float3 pos : POSITION; float4 col : COLOR; };
struct PSIn { float4 pos : SV_POSITION; float4 col : COLOR; };

PSIn VS_Main(VSIn input) {
    PSIn output;
    float c = cos(angle);
    float s = sin(angle);
    float rx = (input.pos.x * c - input.pos.y * s) * scale + offsetX;
    float ry = (input.pos.x * s + input.pos.y * c) * scale + offsetY;
    output.pos = float4(rx, ry, input.pos.z, 1.0f);
    output.col = input.col;
    return output;
}

float4 PS_Main(PSIn input) : SV_TARGET {
    return input.col;
}
)";

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_Create3DPipeline(ID3D12Device* device, Pipeline3DState* outState) {
    if (!device || !outState) return E_INVALIDARG;
    memset(outState, 0, sizeof(Pipeline3DState));

    D3D12_ROOT_PARAMETER param = {};
    param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    param.Constants = { 0, 0, 4 };
    param.ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;

    D3D12_ROOT_SIGNATURE_DESC rsDesc = { 1, &param, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sigBlob = nullptr;
    ID3DBlob* errBlob = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errBlob);
    if (FAILED(hr)) { if (errBlob) errBlob->Release(); return hr; }

    hr = device->CreateRootSignature(0, sigBlob->GetBufferPointer(), sigBlob->GetBufferSize(), IID_PPV_ARGS(&outState->rootSignature));
    sigBlob->Release();
    if (FAILED(hr)) return hr;

    HMODULE hCompiler = LoadLibraryA("d3dcompiler_47.dll");
    if (!hCompiler) return E_FAIL;
    auto fnCompile = (PFN_D3DCompile)GetProcAddress(hCompiler, "D3DCompile");
    if (!fnCompile) return E_FAIL;

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    hr = fnCompile(g_HlslSource, strlen(g_HlslSource), nullptr, nullptr, nullptr, "VS_Main", "vs_5_0", 0, 0, &vsBlob, &errBlob);
    if (FAILED(hr)) { if (errBlob) errBlob->Release(); return hr; }
    hr = fnCompile(g_HlslSource, strlen(g_HlslSource), nullptr, nullptr, nullptr, "PS_Main", "ps_5_0", 0, 0, &psBlob, &errBlob);
    if (FAILED(hr)) { vsBlob->Release(); if (errBlob) errBlob->Release(); return hr; }

    D3D12_INPUT_ELEMENT_DESC layout[2] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = { layout, 2 };
    psoDesc.pRootSignature = outState->rootSignature;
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

    hr = device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&outState->pso));
    vsBlob->Release();
    psBlob->Release();
    return hr;
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_UploadVertexBuffer3D(ID3D12Device* device, const Vertex3D* vertices, uint32_t vertexCount, Pipeline3DState* outState) {
    if (!device || !vertices || vertexCount == 0 || !outState) return E_INVALIDARG;
    const UINT bufSize = vertexCount * sizeof(Vertex3D);
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_UPLOAD };
    D3D12_RESOURCE_DESC rd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, bufSize, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };

    HRESULT hr = device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&outState->vertexBuffer));
    if (FAILED(hr)) return hr;

    void* mapped = nullptr;
    outState->vertexBuffer->Map(0, nullptr, &mapped);
    memcpy(mapped, vertices, bufSize);
    outState->vertexBuffer->Unmap(0, nullptr);

    outState->vbView = { outState->vertexBuffer->GetGPUVirtualAddress(), bufSize, sizeof(Vertex3D) };
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_RecordDraw3DGeometry(ID3D12GraphicsCommandList* cmdList, const Pipeline3DState* state, const float transformConstants[4], uint32_t vertexCount) {
    if (!cmdList || !state || !state->pso || !state->rootSignature || vertexCount == 0) return E_INVALIDARG;
    cmdList->SetPipelineState(state->pso);
    cmdList->SetGraphicsRootSignature(state->rootSignature);
    cmdList->SetGraphicsRoot32BitConstants(0, 4, transformConstants, 0);
    cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    cmdList->IASetVertexBuffers(0, 1, &state->vbView);
    cmdList->DrawInstanced(vertexCount, 1, 0, 0);
    return S_OK;
}
