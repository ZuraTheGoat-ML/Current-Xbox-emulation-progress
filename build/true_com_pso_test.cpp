#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);

int main() {
    ID3D12Device* dev = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));

    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 256, (D3D12_DESCRIPTOR_HEAP_FLAGS)0x80000001, 0 };
    ID3D12DescriptorHeap* heap = nullptr;
    HRESULT hHeap = dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&heap));

    D3D12_ROOT_SIGNATURE_DESC rsDesc = { 0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sig = nullptr; D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &sig, nullptr);
    ID3D12RootSignature* rs = nullptr; dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&rs));

    const char* hlsl = "float4 VS(float3 p:POSITION):SV_POSITION{return float4(p,1);} float4 PS():SV_TARGET{return float4(1,0,0,1);}";
    auto fnComp = (PFN_D3DCompile)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DCompile");
    ID3DBlob *vs = nullptr, *ps = nullptr;
    fnComp(hlsl, strlen(hlsl), nullptr, nullptr, nullptr, "VS", "vs_5_0", 0, 0, &vs, nullptr);
    fnComp(hlsl, strlen(hlsl), nullptr, nullptr, nullptr, "PS", "ps_5_0", 0, 0, &ps, nullptr);

    D3D12_INPUT_ELEMENT_DESC el = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
    pd.InputLayout = { &el, 1 }; pd.pRootSignature = rs;
    pd.VS = { vs->GetBufferPointer(), vs->GetBufferSize() }; pd.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX; pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1; pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM; pd.SampleDesc.Count = 1;
    pd.Flags = (D3D12_PIPELINE_STATE_FLAGS)0x80000000;

    ID3D12PipelineState* pso = nullptr;
    HRESULT hPso = dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
    printf("[TRUE COM] Tainted CreateDescriptorHeap HR=0x%08lX | Tainted CreateGraphicsPipelineState (RTS0+SFI0) HR=0x%08lX | PSO=%p\n", hHeap, hPso, pso);
    return 0;
}
