#include "XGameRuntimeInit.h"
#include "d3d12_xs.h"
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (WINAPI *PFN_D3DCompileFromFile)(LPCWSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
typedef HRESULT (__stdcall *PFN_XGDeswizzle)(const uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t);

struct TexVertex { float pos[4]; float uv[2]; };

static uint32_t EncodeMorton8x8(uint32_t x, uint32_t y, uint32_t w) {
    uint32_t lx = x & 7, ly = y & 7, m = 0;
    for (uint32_t b = 0; b < 3; ++b) m |= (((lx >> b) & 1) << (2 * b)) | (((ly >> b) & 1) << (2 * b + 1));
    return (((y / 8) * ((w + 7) / 8) + (x / 8)) * 64 + m) * 4;
}

int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 1;
    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&dev))) || !dev) return 2;

    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12CommandQueue* q = nullptr;
    if (FAILED(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q))) || !q) return 3;

    D3D12_DESCRIPTOR_HEAP_DESC srvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12DescriptorHeap* srvHeap = nullptr;
    if (FAILED(dev->CreateDescriptorHeap(&srvHd, IID_PPV_ARGS(&srvHeap)))) return 4;

    auto fnComp = (PFN_D3DCompileFromFile)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DCompileFromFile");
    ID3DBlob *vs = nullptr, *ps = nullptr;
    if (!fnComp || FAILED(fnComp(L"D:\\axiom-proof\\samples\\Xbox-GDK-Samples\\Samples\\IntroGraphics\\SimpleTexture\\VertexShader.hlsl", nullptr, nullptr, "main", "vs_5_0", 0, 0, &vs, nullptr))) return 5;
    if (FAILED(fnComp(L"D:\\axiom-proof\\samples\\Xbox-GDK-Samples\\Samples\\IntroGraphics\\SimpleTexture\\PixelShader.hlsl", nullptr, nullptr, "main", "ps_5_0", 0, 0, &ps, nullptr))) return 6;

    ID3D12RootSignature* rs = nullptr;
    if (FAILED(dev->CreateRootSignature(0, vs->GetBufferPointer(), vs->GetBufferSize(), IID_PPV_ARGS(&rs)))) return 7;

    D3D12_INPUT_ELEMENT_DESC ied[2] = {
        { "SV_Position", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",    0, DXGI_FORMAT_R32G32_FLOAT,       0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
    pd.InputLayout = { ied, 2 }; pd.pRootSignature = rs;
    pd.VS = { vs->GetBufferPointer(), vs->GetBufferSize() }; pd.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX; pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1; pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM; pd.SampleDesc.Count = 1;
    ID3D12PipelineState* pso = nullptr;
    if (FAILED(dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso)))) return 8;

    // 1. Generate 128x128 Xbox 8x8 Morton-swizzled RGBA8 checkerboard texture & deswizzle via xg_deswizzle.dll
    const uint32_t W = 128, H = 128, PITCH = 512;
    uint8_t* swiz = (uint8_t*)calloc(W * H, 4);
    uint8_t* lin  = (uint8_t*)calloc(H, PITCH);
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < W; ++x) {
            uint32_t off = EncodeMorton8x8(x, y, W);
            bool chk = (((x / 16) + (y / 16)) & 1) != 0;
            swiz[off + 0] = chk ? 0x20 : 0xF5; swiz[off + 1] = chk ? 0xC8 : 0x45;
            swiz[off + 2] = chk ? 0xFF : 0x30; swiz[off + 3] = 0xFF;
        }
    HMODULE hXg = LoadLibraryExA("D:\\axiom-proof\\build\\xg_deswizzle.dll", NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    auto fnXg = hXg ? (PFN_XGDeswizzle)GetProcAddress(hXg, "XG_DeswizzleTexture2D_RGBA8") : nullptr;
    if (!fnXg || FAILED(fnXg(swiz, lin, W, H, PITCH))) return 9;

    D3D12_HEAP_PROPERTIES dhp = { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_HEAP_PROPERTIES uhp = { D3D12_HEAP_TYPE_UPLOAD };
    D3D12_RESOURCE_DESC td = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* tex = nullptr;
    if (FAILED(dev->CreateCommittedResource(&dhp, D3D12_HEAP_FLAG_NONE, &td, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&tex)))) return 10;

    D3D12_RESOURCE_DESC upRd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, H * PITCH, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* upBuf = nullptr;
    dev->CreateCommittedResource(&uhp, D3D12_HEAP_FLAG_NONE, &upRd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&upBuf));
    void* upPtr = nullptr; upBuf->Map(0, nullptr, &upPtr); memcpy(upPtr, lin, H * PITCH); upBuf->Unmap(0, nullptr);

    D3D12_SHADER_RESOURCE_VIEW_DESC srvd = {};
    srvd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; srvd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING; srvd.Texture2D.MipLevels = 1;
    dev->CreateShaderResourceView(tex, &srvd, srvHeap->GetCPUDescriptorHandleForHeapStart());

    static const TexVertex quad[6] = {
        { { -0.6f,  0.6f, 0.5f, 1.0f }, { 0.0f, 0.0f } }, { {  0.6f,  0.6f, 0.5f, 1.0f }, { 1.0f, 0.0f } }, { {  0.6f, -0.6f, 0.5f, 1.0f }, { 1.0f, 1.0f } },
        { { -0.6f,  0.6f, 0.5f, 1.0f }, { 0.0f, 0.0f } }, { {  0.6f, -0.6f, 0.5f, 1.0f }, { 1.0f, 1.0f } }, { { -0.6f, -0.6f, 0.5f, 1.0f }, { 0.0f, 1.0f } }
    };
    D3D12_RESOURCE_DESC vbRd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, sizeof(quad), 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* vb = nullptr;
    dev->CreateCommittedResource(&uhp, D3D12_HEAP_FLAG_NONE, &vbRd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&vb));
    void* vbPtr = nullptr; vb->Map(0, nullptr, &vbPtr); memcpy(vbPtr, quad, sizeof(quad)); vb->Unmap(0, nullptr);
    D3D12_VERTEX_BUFFER_VIEW vbv = { vb->GetGPUVirtualAddress(), sizeof(quad), sizeof(TexVertex) };

    D3D12_RESOURCE_DESC rtd = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 384, 384, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET };
    ID3D12Resource* rt = nullptr;
    dev->CreateCommittedResource(&dhp, D3D12_HEAP_FLAG_NONE, &rtd, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&rt));
    D3D12_DESCRIPTOR_HEAP_DESC rtvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12DescriptorHeap* rtvH = nullptr; dev->CreateDescriptorHeap(&rtvHd, IID_PPV_ARGS(&rtvH));
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvH->GetCPUDescriptorHandleForHeapStart();
    dev->CreateRenderTargetView(rt, nullptr, rtv);

    ID3D12CommandAllocator* al = nullptr; ID3D12GraphicsCommandList* cmd = nullptr; ID3D12Fence* fn = nullptr;
    dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&al));
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al, pso, IID_PPV_ARGS(&cmd));
    dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fn));

    // Upload deswizzled texture & transition to PIXEL_SHADER_RESOURCE
    D3D12_TEXTURE_COPY_LOCATION dstLoc = { tex, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, { 0 } };
    D3D12_TEXTURE_COPY_LOCATION srcLoc = { upBuf, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {} };
    srcLoc.PlacedFootprint.Footprint = { DXGI_FORMAT_R8G8B8A8_UNORM, W, H, 1, PITCH };
    cmd->CopyTextureRegion(&dstLoc, 0, 0, 0, &srcLoc, nullptr);
    D3D12_RESOURCE_BARRIER tb = {}; tb.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    tb.Transition = { tex, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE };
    cmd->ResourceBarrier(1, &tb);

    AxiomGdk_SetFrameIntervalX(dev, nullptr, D3D12XBOX_FRAME_INTERVAL_60_HZ, 1, 0);
    D3D12_VIEWPORT vp = { 0, 0, 384, 384, 0, 1 }; D3D12_RECT sc = { 0, 0, 384, 384 };
    D3D12XBOX_FRAME_PIPELINE_TOKEN tok = D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL;
    UINT64 fv = 0;

    for (int f = 0; f < 300; ++f) {
        AxiomGdk_ScheduleFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0);
        AxiomGdk_WaitFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 1000, nullptr, 0, &tok);
        if (f > 0) { al->Reset(); cmd->Reset(al, pso); }
        const float bg[4] = { 0.08f, 0.09f, 0.14f, 1.0f };
        cmd->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        cmd->ClearRenderTargetView(rtv, bg, 0, nullptr);
        cmd->RSSetViewports(1, &vp); cmd->RSSetScissorRects(1, &sc);
        cmd->SetGraphicsRootSignature(rs);
        ID3D12DescriptorHeap* heaps[1] = { srvHeap };
        cmd->SetDescriptorHeaps(1, heaps);
        cmd->SetGraphicsRootDescriptorTable(0, srvHeap->GetGPUDescriptorHandleForHeapStart());
        cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        cmd->IASetVertexBuffers(0, 1, &vbv);
        cmd->DrawInstanced(6, 1, 0, 0);
        if (FAILED(cmd->Close())) return 11;
        ID3D12CommandList* lists[1] = { cmd };
        q->ExecuteCommandLists(1, lists);
        D3D12XBOX_PRESENT_PLANE_PARAMETERS plane = {}; plane.Token = tok; plane.ResourceCount = 1; plane.ppResources = &rt;
        if (FAILED(AxiomGdk_PresentX(q, 1, &plane, nullptr))) return 12;
        q->Signal(fn, ++fv);
        while (fn->GetCompletedValue() < fv) Sleep(1);
    }

    free(swiz); free(lin);
    XGameRuntimeUninitialize();
    printf("[SIMPLE TEXTURE GDK GATE] 300 LIVE WINDOWED FRAMES rendered (Morton Deswizzle + SRV + PresentX, rc=0)\n");
    return 0;
}
