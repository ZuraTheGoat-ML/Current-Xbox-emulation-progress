#include "XGameRuntimeInit.h"
#include "GameInput.h"
#include "d3d12_xs.h"
#include <d3dcompiler.h>
#include <stdio.h>
#include <string.h>

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);

struct SimpleVertex { float pos[4]; float col[4]; };

int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 1; IGameInput* pInput = nullptr; if (FAILED(GameInputCreate(&pInput)) || !pInput) return 16;
    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&dev))) || !dev) return 2;

    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12CommandQueue* q = nullptr;
    if (FAILED(dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q))) || !q) return 3;

    typedef HRESULT (WINAPI *PFN_D3DCompileFromFile)(LPCWSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
    auto fnCompFile = (PFN_D3DCompileFromFile)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DCompileFromFile");
    if (!fnCompFile) return 4;
    ID3DBlob *vs = nullptr, *ps = nullptr, *err = nullptr;
    if (FAILED(fnCompFile(L"D:\\axiom-proof\\samples\\Xbox-GDK-Samples\\Samples\\IntroGraphics\\SimpleTriangle\\VertexShader.hlsl", nullptr, nullptr, "main", "vs_5_0", 0, 0, &vs, &err))) {
        if (err) printf("VS ERR: %s\n", (char*)err->GetBufferPointer());
        return 5;
    }
    if (FAILED(fnCompFile(L"D:\\axiom-proof\\samples\\Xbox-GDK-Samples\\Samples\\IntroGraphics\\SimpleTriangle\\PixelShader.hlsl", nullptr, nullptr, "main", "ps_5_0", 0, 0, &ps, &err))) return 6;

    ID3D12RootSignature* rs = nullptr;
    if (FAILED(dev->CreateRootSignature(0, vs->GetBufferPointer(), vs->GetBufferSize(), IID_PPV_ARGS(&rs)))) return 7;

    D3D12_INPUT_ELEMENT_DESC ied[2] = {
        { "SV_Position", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "COLOR",       0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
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

    static const SimpleVertex verts[3] = {
        { {  0.0f,  0.5f, 0.5f, 1.0f }, { 1.0f, 0.0f, 0.0f, 1.0f } },
        { {  0.5f, -0.5f, 0.5f, 1.0f }, { 0.0f, 1.0f, 0.0f, 1.0f } },
        { { -0.5f, -0.5f, 0.5f, 1.0f }, { 0.0f, 0.0f, 1.0f, 1.0f } }
    };
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_UPLOAD };
    D3D12_RESOURCE_DESC rd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, sizeof(verts), 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* vb = nullptr;
    if (FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&vb)))) return 9;
    void* mapped = nullptr; vb->Map(0, nullptr, &mapped); memcpy(mapped, verts, sizeof(verts)); vb->Unmap(0, nullptr);
    D3D12_VERTEX_BUFFER_VIEW vbv = { vb->GetGPUVirtualAddress(), sizeof(verts), sizeof(SimpleVertex) };

    D3D12_RESOURCE_DESC rtd = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 256, 256, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET };
    D3D12_HEAP_PROPERTIES dhp = { D3D12_HEAP_TYPE_DEFAULT };
    ID3D12Resource* rt = nullptr;
    if (FAILED(dev->CreateCommittedResource(&dhp, D3D12_HEAP_FLAG_NONE, &rtd, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&rt)))) return 10;

    D3D12_DESCRIPTOR_HEAP_DESC rtvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12DescriptorHeap* rtvH = nullptr; dev->CreateDescriptorHeap(&rtvHd, IID_PPV_ARGS(&rtvH));
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvH->GetCPUDescriptorHandleForHeapStart();
    dev->CreateRenderTargetView(rt, nullptr, rtv);

    ID3D12CommandAllocator* al = nullptr; ID3D12GraphicsCommandList* cmd = nullptr; ID3D12Fence* fn = nullptr;
    dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&al));
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al, pso, IID_PPV_ARGS(&cmd));
    dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fn));

    if (FAILED(AxiomGdk_SetFrameIntervalX(dev, nullptr, D3D12XBOX_FRAME_INTERVAL_60_HZ, 1, 0))) return 11;
    D3D12_VIEWPORT vp = { 0, 0, 256, 256, 0, 1 }; D3D12_RECT sc = { 0, 0, 256, 256 };
    D3D12XBOX_FRAME_PIPELINE_TOKEN tok = D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL;
    UINT64 fv = 0;

    float offsetX = 0.0f;
    for (int f = 0; f < 480; ++f) {
        GameInputGamepadState pad = {};
        void** giVtbl = *(void***)pInput;
        void* pRd = nullptr;
        if (SUCCEEDED(((HRESULT (__stdcall *)(void*, uint32_t, void*, void**))giVtbl[3])(pInput, 0x00000008, nullptr, &pRd)) && pRd) {
            void** rdVtbl = *(void***)pRd;
            ((bool (__stdcall *)(void*, GameInputGamepadState*))rdVtbl[11])(pRd, &pad);
            ((ULONG (__stdcall *)(void*))rdVtbl[2])(pRd);
        }
        offsetX += pad.leftThumbstickX * 0.02f;
        if (offsetX < -0.5f) offsetX = -0.5f;
        if (offsetX >  0.5f) offsetX =  0.5f;
        bool tint = (pad.buttons & 0x0010) != 0;
        SimpleVertex dynVerts[3] = {
            { {  0.0f + offsetX,  0.5f, 0.5f, 1.0f }, { 1.0f, tint ? 0.85f : 0.0f, 0.0f, 1.0f } },
            { {  0.5f + offsetX, -0.5f, 0.5f, 1.0f }, { tint ? 1.0f : 0.0f, 1.0f, 0.0f, 1.0f } },
            { { -0.5f + offsetX, -0.5f, 0.5f, 1.0f }, { tint ? 1.0f : 0.0f, tint ? 0.85f : 0.0f, 1.0f, 1.0f } }
        };
        void* vbPtr = nullptr; vb->Map(0, nullptr, &vbPtr); memcpy(vbPtr, dynVerts, sizeof(dynVerts)); vb->Unmap(0, nullptr);
        if (FAILED(AxiomGdk_ScheduleFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0))) return 12;
        if (FAILED(AxiomGdk_WaitFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 1000, nullptr, 0, &tok))) return 13;
        if (f > 0) { al->Reset(); cmd->Reset(al, pso); }
        const float clearCol[4] = { 0.05f, 0.05f, 0.1f, 1.0f };
        cmd->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        cmd->ClearRenderTargetView(rtv, clearCol, 0, nullptr);
        cmd->RSSetViewports(1, &vp); cmd->RSSetScissorRects(1, &sc);
        cmd->SetGraphicsRootSignature(rs);
        cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        cmd->IASetVertexBuffers(0, 1, &vbv);
        cmd->DrawInstanced(3, 1, 0, 0);
        if (FAILED(cmd->Close())) return 14;
        ID3D12CommandList* lists[1] = { cmd };
        q->ExecuteCommandLists(1, lists);
        D3D12XBOX_PRESENT_PLANE_PARAMETERS plane = {}; plane.Token = tok; plane.ResourceCount = 1; plane.ppResources = &rt; if (FAILED(AxiomGdk_PresentX(q, 1, &plane, nullptr))) return 15;
        q->Signal(fn, ++fv);
        while (fn->GetCompletedValue() < fv) Sleep(1);
    }

    ((ULONG (__stdcall *)(void*))(*(void***)pInput)[2])(pInput); XGameRuntimeUninitialize();
    printf("[SIMPLE TRIANGLE GDK GATE] 480 LIVE INTERACTIVE FRAMES (GameInputCreate + PresentX) rendered via PresentX DXGI swapchain copy (lastToken=%llu, fence=%llu, rc=0)\n", tok, fv);
    return 0;
}







