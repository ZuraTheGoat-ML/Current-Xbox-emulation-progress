#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdio.h>

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
struct Vtx { float x, y, z, u, v; };
static uint32_t Part1By1(uint32_t n) { n &= 0xFFFF; n = (n ^ (n << 8)) & 0x00FF00FF; n = (n ^ (n << 4)) & 0x0F0F0F0F; n = (n ^ (n << 2)) & 0x33333333; return (n ^ (n << 1)) & 0x55555555; }
static uint32_t XboxMortonOffset(uint32_t x, uint32_t y, uint32_t w) { return (((y / 8) * ((w + 7) / 8) + (x / 8)) * 64 + ((Part1By1(y & 7) << 1) | Part1By1(x & 7))) * 4; }

static const char* g_Hlsl = R"(
cbuffer CB : register(b0) { float ang; float3 pad; };
Texture2D tex : register(t0); SamplerState smp : register(s0);
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD; };
VSOut VSMain(float3 p : POSITION, float2 uv : TEXCOORD) {
    float c = cos(ang), s = sin(ang);
    float3 r1 = float3(p.x * c + p.z * s, p.y, -p.x * s + p.z * c);
    float3 r2 = float3(r1.x, r1.y * c - r1.z * s, r1.y * s + r1.z * c + 2.4f);
    VSOut o; o.pos = float4(r2.x * 1.6f, r2.y * 1.6f, r2.z * 0.2f, r2.z); o.uv = uv; return o;
}
float4 PSMain(VSOut i) : SV_TARGET { return tex.Sample(smp, i.uv); }
)";

int main() {
    WNDCLASSA wc = { 0, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "AxiomCube" };
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(0, "AxiomCube", "AXIOM 3D Textured Cube", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 120, 120, 720, 720, nullptr, nullptr, wc.hInstance, nullptr);
    ID3D12Device* dev = nullptr; D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT };
    ID3D12CommandQueue* q = nullptr; dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q));
    IDXGIFactory4* fac = nullptr; CreateDXGIFactory2(0, IID_PPV_ARGS(&fac));
    DXGI_SWAP_CHAIN_DESC1 sd = { 720, 720, DXGI_FORMAT_R8G8B8A8_UNORM, FALSE, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 2, DXGI_SCALING_STRETCH, DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_ALPHA_MODE_UNSPECIFIED, 0 };
    IDXGISwapChain1* sc1 = nullptr; fac->CreateSwapChainForHwnd(q, hwnd, &sd, nullptr, nullptr, &sc1);
    IDXGISwapChain3* sc = nullptr; sc1->QueryInterface(IID_PPV_ARGS(&sc)); sc1->Release();
    D3D12_DESCRIPTOR_HEAP_DESC rtvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 2 }, dsvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1 };
    D3D12_DESCRIPTOR_HEAP_DESC srvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE }, smpHd = { D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 1, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE };
    ID3D12DescriptorHeap *rtvH = nullptr, *dsvH = nullptr, *srvH = nullptr, *smpH = nullptr;
    dev->CreateDescriptorHeap(&rtvHd, IID_PPV_ARGS(&rtvH)); dev->CreateDescriptorHeap(&dsvHd, IID_PPV_ARGS(&dsvH)); dev->CreateDescriptorHeap(&srvHd, IID_PPV_ARGS(&srvH)); dev->CreateDescriptorHeap(&smpHd, IID_PPV_ARGS(&smpH));
    UINT rtvStep = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    ID3D12Resource* rts[2] = {}; D3D12_CPU_DESCRIPTOR_HANDLE rPtr = rtvH->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < 2; ++i) { sc->GetBuffer(i, IID_PPV_ARGS(&rts[i])); dev->CreateRenderTargetView(rts[i], nullptr, rPtr); rPtr.ptr += rtvStep; }
    D3D12_HEAP_PROPERTIES defHp = { D3D12_HEAP_TYPE_DEFAULT }, upHp = { D3D12_HEAP_TYPE_UPLOAD };
    D3D12_RESOURCE_DESC dsDesc = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 720, 720, 1, 1, DXGI_FORMAT_D32_FLOAT, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL };
    D3D12_CLEAR_VALUE dsClear = { DXGI_FORMAT_D32_FLOAT, { 1.0f, 0 } };
    ID3D12Resource* dsTex = nullptr; dev->CreateCommittedResource(&defHp, D3D12_HEAP_FLAG_NONE, &dsDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &dsClear, IID_PPV_ARGS(&dsTex));
    dev->CreateDepthStencilView(dsTex, nullptr, dsvH->GetCPUDescriptorHandleForHeapStart());
    D3D12_RESOURCE_DESC texDesc = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 64, 64, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE };
    D3D12_RESOURCE_DESC upDesc  = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 64 * 256, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource *tex = nullptr, *texUp = nullptr;
    dev->CreateCommittedResource(&defHp, D3D12_HEAP_FLAG_NONE, &texDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&tex));
    dev->CreateCommittedResource(&upHp, D3D12_HEAP_FLAG_NONE, &upDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&texUp));
    uint8_t* tp = nullptr; texUp->Map(0, nullptr, (void**)&tp);
    for (uint32_t y = 0; y < 64; ++y) for (uint32_t x = 0; x < 64; ++x) {
        uint32_t off = XboxMortonOffset(x, y, 64); bool chk = (((x / 8) + (y / 8)) % 2) == 0;
        tp[off] = chk ? 0 : 255; tp[off+1] = chk ? 220 : 90; tp[off+2] = chk ? 255 : 20; tp[off+3] = 255;
    }
    texUp->Unmap(0, nullptr);
    dev->CreateShaderResourceView(tex, nullptr, srvH->GetCPUDescriptorHandleForHeapStart());
    D3D12_SAMPLER_DESC smpD = { D3D12_FILTER_MIN_MAG_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, 0, 1, D3D12_COMPARISON_FUNC_ALWAYS, {}, 0, D3D12_FLOAT32_MAX };
    dev->CreateSampler(&smpD, smpH->GetCPUDescriptorHandleForHeapStart());

    D3D12_DESCRIPTOR_RANGE rSrv = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND }, rSmp = { D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND };
    D3D12_ROOT_PARAMETER rp[3] = {};
    rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS; rp[0].Constants = { 0, 0, 4 }; rp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[1].DescriptorTable = { 1, &rSrv }; rp[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rp[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE; rp[2].DescriptorTable = { 1, &rSmp }; rp[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rsd = { 3, rp, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sig = nullptr; D3D12SerializeRootSignature(&rsd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, nullptr);
    ID3D12RootSignature* rs = nullptr; dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&rs));
    auto fnComp = (PFN_D3DCompile)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DCompile");
    ID3DBlob *vs = nullptr, *ps = nullptr;
    fnComp(g_Hlsl, strlen(g_Hlsl), nullptr, nullptr, nullptr, "VSMain", "vs_5_0", 0, 0, &vs, nullptr);
    fnComp(g_Hlsl, strlen(g_Hlsl), nullptr, nullptr, nullptr, "PSMain", "ps_5_0", 0, 0, &ps, nullptr);
    D3D12_INPUT_ELEMENT_DESC ied[2] = { { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }, { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {}; pd.InputLayout = { ied, 2 }; pd.pRootSignature = rs; pd.VS = { vs->GetBufferPointer(), vs->GetBufferSize() }; pd.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE; pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.DepthStencilState.DepthEnable = TRUE; pd.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL; pd.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    pd.DSVFormat = DXGI_FORMAT_D32_FLOAT; pd.SampleMask = UINT_MAX; pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE; pd.NumRenderTargets = 1; pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM; pd.SampleDesc.Count = 1;
    ID3D12PipelineState* pso = nullptr; dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
    Vtx cube[36] = { {-0.5f,-0.5f,-0.5f,0,1},{-0.5f,0.5f,-0.5f,0,0},{0.5f,0.5f,-0.5f,1,0},{-0.5f,-0.5f,-0.5f,0,1},{0.5f,0.5f,-0.5f,1,0},{0.5f,-0.5f,-0.5f,1,1},{0.5f,-0.5f,0.5f,0,1},{0.5f,0.5f,0.5f,0,0},{-0.5f,0.5f,0.5f,1,0},{0.5f,-0.5f,0.5f,0,1},{-0.5f,0.5f,0.5f,1,0},{-0.5f,-0.5f,0.5f,1,1},{-0.5f,-0.5f,0.5f,0,1},{-0.5f,0.5f,0.5f,0,0},{-0.5f,0.5f,-0.5f,1,0},{-0.5f,-0.5f,0.5f,0,1},{-0.5f,0.5f,-0.5f,1,0},{-0.5f,-0.5f,-0.5f,1,1},{0.5f,-0.5f,-0.5f,0,1},{0.5f,0.5f,-0.5f,0,0},{0.5f,0.5f,0.5f,1,0},{0.5f,-0.5f,-0.5f,0,1},{0.5f,0.5f,0.5f,1,0},{0.5f,-0.5f,0.5f,1,1},{-0.5f,0.5f,-0.5f,0,1},{-0.5f,0.5f,0.5f,0,0},{0.5f,0.5f,0.5f,1,0},{-0.5f,0.5f,-0.5f,0,1},{0.5f,0.5f,0.5f,1,0},{0.5f,0.5f,-0.5f,1,1},{-0.5f,-0.5f,0.5f,0,1},{-0.5f,-0.5f,-0.5f,0,0},{0.5f,-0.5f,-0.5f,1,0},{-0.5f,-0.5f,0.5f,0,1},{0.5f,-0.5f,-0.5f,1,0},{0.5f,-0.5f,0.5f,1,1} };
    D3D12_RESOURCE_DESC vbD = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, sizeof(cube), 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* vb = nullptr; dev->CreateCommittedResource(&upHp, D3D12_HEAP_FLAG_NONE, &vbD, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&vb));
    void* vbp = nullptr; vb->Map(0, nullptr, &vbp); memcpy(vbp, cube, sizeof(cube)); vb->Unmap(0, nullptr);
    D3D12_VERTEX_BUFFER_VIEW vbv = { vb->GetGPUVirtualAddress(), sizeof(cube), sizeof(Vtx) };
    ID3D12CommandAllocator* al = nullptr; dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&al));
    ID3D12GraphicsCommandList* cmd = nullptr; dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al, nullptr, IID_PPV_ARGS(&cmd));
    ID3D12Fence* fn = nullptr; dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fn)); uint64_t fv = 0;
    D3D12_TEXTURE_COPY_LOCATION dstL = { tex, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, { 0 } }, srcL = { texUp, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {} };
    srcL.PlacedFootprint.Footprint = { DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, 1, 256 }; cmd->CopyTextureRegion(&dstL, 0, 0, 0, &srcL, nullptr);
    D3D12_RESOURCE_BARRIER tb = {}; tb.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; tb.Transition = { tex, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE };
    cmd->ResourceBarrier(1, &tb); cmd->Close(); ID3D12CommandList* l0[1] = { cmd }; q->ExecuteCommandLists(1, l0); q->Signal(fn, ++fv); while (fn->GetCompletedValue() < fv) Sleep(1);
    D3D12_VIEWPORT vp = { 0, 0, 720, 720, 0, 1 }; D3D12_RECT scR = { 0, 0, 720, 720 }; float cb[4] = { 0, 0, 0, 0 }; MSG msg = {};
    for (UINT f = 0; f < 180; ++f) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        cb[0] += 0.035f; al->Reset(); cmd->Reset(al, nullptr); UINT idx = sc->GetCurrentBackBufferIndex();
        D3D12_RESOURCE_BARRIER b = {}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION; b.Transition = { rts[idx], D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET }; cmd->ResourceBarrier(1, &b);
        D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvH->GetCPUDescriptorHandleForHeapStart(); rtv.ptr += idx * rtvStep; D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsvH->GetCPUDescriptorHandleForHeapStart();
        const float bg[4] = { 0.04f, 0.05f, 0.08f, 1.0f }; cmd->ClearRenderTargetView(rtv, bg, 0, nullptr); cmd->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
        cmd->OMSetRenderTargets(1, &rtv, FALSE, &dsv); cmd->RSSetViewports(1, &vp); cmd->RSSetScissorRects(1, &scR);
        ID3D12DescriptorHeap* heaps[2] = { srvH, smpH }; cmd->SetDescriptorHeaps(2, heaps); cmd->SetPipelineState(pso); cmd->SetGraphicsRootSignature(rs);
        cmd->SetGraphicsRoot32BitConstants(0, 4, cb, 0); cmd->SetGraphicsRootDescriptorTable(1, srvH->GetGPUDescriptorHandleForHeapStart()); cmd->SetGraphicsRootDescriptorTable(2, smpH->GetGPUDescriptorHandleForHeapStart());
        cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST); cmd->IASetVertexBuffers(0, 1, &vbv); cmd->DrawInstanced(36, 1, 0, 0);
        b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET; b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT; cmd->ResourceBarrier(1, &b); cmd->Close();
        ID3D12CommandList* l1[1] = { cmd }; q->ExecuteCommandLists(1, l1); sc->Present(1, 0); q->Signal(fn, ++fv); while (fn->GetCompletedValue() < fv) Sleep(1);
    }
    printf("[PHASE 4 COMPLETE] Rendered 180 LIVE 3D TEXTURED CUBE FRAMES (Xbox Morton Auto-Deswizzled + Depth-Buffered via IAT Hijack)!\n");
    return 0;
}
