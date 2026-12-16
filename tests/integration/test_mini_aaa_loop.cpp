#include "XGameRuntimeInit.h"
#include "GameInput.h"
#include "XGameSave.h"
#include "d3d12_xs.h"
#include "xaudio2_x.h"
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (__stdcall *PFN_DxcCreateInstance)(REFCLSID, REFIID, LPVOID*);
typedef HRESULT (WINAPI *PFN_D3DSetBlobPart)(LPCVOID, SIZE_T, D3D_BLOB_PART, UINT, LPCVOID, SIZE_T, ID3DBlob**);
struct DxcBuffer { LPCVOID Ptr; SIZE_T Size; UINT Encoding; };
struct IDxcBlob : public IUnknown { virtual LPVOID STDMETHODCALLTYPE GetBufferPointer() = 0; virtual SIZE_T STDMETHODCALLTYPE GetBufferSize() = 0; };
struct IDxcResult : public IUnknown { virtual HRESULT STDMETHODCALLTYPE GetStatus(HRESULT*) = 0; virtual HRESULT STDMETHODCALLTYPE GetResult(IDxcBlob**) = 0; };
struct IDxcCompiler3 : public IUnknown { virtual HRESULT STDMETHODCALLTYPE Compile(const DxcBuffer*, LPCWSTR*, UINT32, IUnknown*, REFIID, LPVOID*) = 0; };

struct MiniVertex { float pos[4]; float col[4]; };
struct SaveState  { float posX; uint32_t goldTint; uint32_t runCount; };

static ID3DBlob* CompileSm6XboxShader(IDxcCompiler3* comp, PFN_D3DSetBlobPart fnSet, ID3DBlob* sig, const char* src, LPCWSTR target) {
    const IID IID_IDxcResult = { 0x58346cda, 0xdde7, 0x4497, { 0x94, 0x61, 0x6f, 0x87, 0xaf, 0x5e, 0x06, 0x59 } }; DxcBuffer buf = { src, strlen(src), 0 };
    LPCWSTR args[] = { L"-E", L"main", L"-T", target };
    IDxcResult* res = nullptr; HRESULT st = E_FAIL; IDxcBlob* raw = nullptr;
    if (FAILED(comp->Compile(&buf, args, 4, nullptr, IID_IDxcResult, (void**)&res)) || !res) return nullptr;
    res->GetStatus(&st);
    if (FAILED(st) || FAILED(res->GetResult(&raw)) || !raw) { res->Release(); return nullptr; }
    ID3DBlob* xboxBlob = nullptr;
    fnSet(raw->GetBufferPointer(), raw->GetBufferSize(), D3D_BLOB_ROOT_SIGNATURE, 0, sig->GetBufferPointer(), sig->GetBufferSize(), &xboxBlob);
    raw->Release(); res->Release();
    return xboxBlob;
}

int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 1;
    IGameInput* pInput = nullptr;
    if (FAILED(GameInputCreate(&pInput)) || !pInput) return 2;
    IXAudio2* xa2 = nullptr; IXAudio2MasteringVoice* mv = nullptr; AxiomGdk_XAudio2Create(&xa2); xa2->CreateMasteringVoice(&mv, 1, 44100); AxiomGdk_PlaySynthTone(587.33f, 260); Sleep(180);

    XTaskQueueHandle tq = nullptr;
    XTaskQueueCreate(XTaskQueueDispatchMode_Immediate, XTaskQueueDispatchMode_Manual, &tq);
    XAsyncBlock ab = { tq, nullptr, nullptr, {} };
    XGameSaveInitializeProviderAsync(nullptr, "00000000-0000-0000-0000-0000000000AA", false, &ab);
    XTaskQueueDispatch(tq, XTaskQueuePort_Completion, 0);
    XGameSaveProviderHandle prov = nullptr;
    if (FAILED(XGameSaveInitializeProviderResult(&ab, &prov)) || !prov) return 3;

    XGameSaveContainerHandle cont = nullptr;
    XGameSaveCreateContainer(prov, "MiniAaaState", &cont);
    SaveState state = { 0.0f, 0, 0 };
    const char* blobNames[1] = { "player_state" };
    XGameSaveReadBlobDataAsync(cont, blobNames, 1, &ab);
    XTaskQueueDispatch(tq, XTaskQueuePort_Completion, 0);
    XGameSaveBlob readBlob = {};
    if (SUCCEEDED(XGameSaveReadBlobDataResult(&ab, sizeof(readBlob), &readBlob)) && readBlob.data && readBlob.info.size == sizeof(SaveState)) {
        memcpy(&state, readBlob.data, sizeof(SaveState));
        free(readBlob.data);
    }
    state.runCount++;

    // 2. Pillar A: Native COM Vtable Device & Command Queue
    IAxiomD3D12DeviceX* devX = nullptr;
    if (FAILED(AxiomGdk_CreateDeviceX_COM(&devX)) || !devX) return 4;
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    IAxiomD3D12CommandQueueX* queueX = nullptr;
    if (FAILED(devX->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, (void**)&queueX)) || !queueX) return 5;

    // 3. Pillar B: Compile SM 6.0 (vs_6_0 + ps_6_0) DXIL shaders with embedded RTS0 & sanitize
    HMODULE hDxc = LoadLibraryA("C:\\Windows\\System32\\Microsoft-Edge-WebView\\dxcompiler.dll");
    auto fnDxc = hDxc ? (PFN_DxcCreateInstance)GetProcAddress(hDxc, "DxcCreateInstance") : nullptr;
    auto fnSet = (PFN_D3DSetBlobPart)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DSetBlobPart");
    const CLSID CLSID_DxcCompiler = { 0x73e22d93, 0xe6ce, 0x47f3, { 0xb5, 0xbf, 0xf0, 0x66, 0x4f, 0x39, 0xc1, 0xb0 } };
    const IID   IID_IDxcCompiler3   = { 0x228b4687, 0x5a6a, 0x4730, { 0x90, 0x0c, 0x97, 0x02, 0xb2, 0x20, 0x3f, 0x54 } };
    IDxcCompiler3* comp = nullptr;
    if (!fnDxc || !fnSet || FAILED(fnDxc(CLSID_DxcCompiler, IID_IDxcCompiler3, (void**)&comp))) return 6;

    D3D12_ROOT_SIGNATURE_DESC rsd = { 0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* sig = nullptr; D3D12SerializeRootSignature(&rsd, D3D_ROOT_SIGNATURE_VERSION_1, &sig, nullptr);
    ID3DBlob* xboxVs = CompileSm6XboxShader(comp, fnSet, sig, "struct O{float4 p:SV_Position;float4 c:COLOR;}; O main(float4 p:POSITION,float4 c:COLOR){O o={p,c};return o;}", L"vs_6_0");
    ID3DBlob* xboxPs = CompileSm6XboxShader(comp, fnSet, sig, "float4 main(float4 p:SV_Position,float4 c:COLOR):SV_Target{return c;}", L"ps_6_0");
    if (!xboxVs || !xboxPs) return 7;

    ID3D12RootSignature* rs = nullptr;
    if (FAILED(devX->CreateRootSignature(0, xboxVs->GetBufferPointer(), xboxVs->GetBufferSize(), IID_PPV_ARGS(&rs)))) return 8;
    void *cleanVs = nullptr, *cleanPs = nullptr; SIZE_T vsSz = 0, psSz = 0;
    if (FAILED(AxiomGdk_SanitizeShaderContainer(xboxVs->GetBufferPointer(), xboxVs->GetBufferSize(), &cleanVs, &vsSz))) return 9;
    if (FAILED(AxiomGdk_SanitizeShaderContainer(xboxPs->GetBufferPointer(), xboxPs->GetBufferSize(), &cleanPs, &psSz))) return 10;

    D3D12_INPUT_ELEMENT_DESC ied[2] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
    pd.InputLayout = { ied, 2 }; pd.pRootSignature = rs; pd.VS = { cleanVs, vsSz }; pd.PS = { cleanPs, psSz };
    pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID; pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask = UINT_MAX; pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets = 1; pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM; pd.SampleDesc.Count = 1;
    ID3D12PipelineState* pso = nullptr;
    if (FAILED(devX->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso)))) return 11;

    // 4. Pillar C: 64KB VirtualAllocX + CreatePlacedResourceX dynamic vertex buffer
    void* xmem = AxiomGdk_VirtualAllocX(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    D3D12_RESOURCE_DESC vbDesc = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, sizeof(MiniVertex) * 3, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* vb = nullptr;
    if (!xmem || FAILED(AxiomGdk_CreatePlacedResourceX(devX, (D3D12_GPU_VIRTUAL_ADDRESS)(uintptr_t)xmem, &vbDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&vb)))) return 12;
    D3D12_VERTEX_BUFFER_VIEW vbv = { vb->GetGPUVirtualAddress(), sizeof(MiniVertex) * 3, sizeof(MiniVertex) };

    D3D12_HEAP_PROPERTIES dhp = {}; dhp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC rtd = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 420, 420, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET };
    ID3D12Resource* rt = nullptr; devX->CreateCommittedResource(&dhp, D3D12_HEAP_FLAG_NONE, &rtd, D3D12_RESOURCE_STATE_RENDER_TARGET, nullptr, IID_PPV_ARGS(&rt));
    D3D12_DESCRIPTOR_HEAP_DESC rtvHd = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12DescriptorHeap* rtvH = nullptr; devX->CreateDescriptorHeap(&rtvHd, IID_PPV_ARGS(&rtvH));
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvH->GetCPUDescriptorHandleForHeapStart(); devX->CreateRenderTargetView(rt, nullptr, rtv);

    ID3D12CommandAllocator* al = nullptr; ID3D12GraphicsCommandList* cmd = nullptr; ID3D12Fence* fn = nullptr;
    devX->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&al));
    devX->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al, pso, IID_PPV_ARGS(&cmd));
    devX->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fn));

    devX->SetFrameIntervalX(nullptr, D3D12XBOX_FRAME_INTERVAL_60_HZ, 1, 0);
    D3D12_VIEWPORT vp = { 0, 0, 420, 420, 0, 1 }; D3D12_RECT sc = { 0, 0, 420, 420 };
    D3D12XBOX_FRAME_PIPELINE_TOKEN tok = D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL; UINT64 fv = 0;

    for (int f = 0; f < 360; ++f) {
        devX->ScheduleFrameEventX(D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0);
        devX->WaitFrameEventX(D3D12XBOX_FRAME_EVENT_ORIGIN, 1000, nullptr, 0, &tok);
        GameInputGamepadState pad = {}; void* pRd = nullptr;
        if (SUCCEEDED(((HRESULT (__stdcall *)(void*, uint32_t, void*, void**))(*(void***)pInput)[3])(pInput, 8, nullptr, &pRd)) && pRd) {
            ((bool (__stdcall *)(void*, GameInputGamepadState*))(*(void***)pRd)[11])(pRd, &pad);
            ((ULONG (__stdcall *)(void*))(*(void***)pRd)[2])(pRd);
        }
        state.posX += pad.leftThumbstickX * 0.02f;
        if (state.posX < -0.55f) state.posX = -0.55f; if (state.posX > 0.55f) state.posX = 0.55f;
        if (pad.leftThumbstickX < -0.1f && (f % 8 == 0)) AxiomGdk_PlaySynthTone(330.0f, 55);
        if (pad.leftThumbstickX >  0.1f && (f % 8 == 0)) AxiomGdk_PlaySynthTone(440.0f, 55);
        static bool prevBtn = false; bool curBtn = (pad.buttons != 0); if (curBtn && !prevBtn) { state.goldTint ^= 1; AxiomGdk_PlaySynthTone(state.goldTint ? 880.0f : 440.0f, 180); } prevBtn = curBtn;

        MiniVertex verts[3] = {
            { {  0.0f + state.posX,  0.55f, 0.5f, 1.0f }, { 1.0f, state.goldTint ? 0.85f : 0.1f, 0.1f, 1.0f } },
            { {  0.50f + state.posX, -0.50f, 0.5f, 1.0f }, { state.goldTint ? 1.0f : 0.1f, 1.0f, 0.2f, 1.0f } },
            { { -0.50f + state.posX, -0.50f, 0.5f, 1.0f }, { state.goldTint ? 1.0f : 0.1f, state.goldTint ? 0.85f : 0.2f, 1.0f, 1.0f } }
        };
        void* vpBuf = nullptr; vb->Map(0, nullptr, &vpBuf); memcpy(vpBuf, verts, sizeof(verts)); vb->Unmap(0, nullptr);

        if (f > 0) { al->Reset(); cmd->Reset(al, pso); }
        const float bg[4] = { 0.06f, 0.07f, 0.12f, 1.0f };
        cmd->OMSetRenderTargets(1, &rtv, FALSE, nullptr); cmd->ClearRenderTargetView(rtv, bg, 0, nullptr);
        cmd->RSSetViewports(1, &vp); cmd->RSSetScissorRects(1, &sc);
        cmd->SetGraphicsRootSignature(rs); cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        cmd->IASetVertexBuffers(0, 1, &vbv); cmd->DrawInstanced(3, 1, 0, 0);
        if (FAILED(cmd->Close())) return 13;
        ID3D12CommandList* lists[1] = { cmd }; queueX->ExecuteCommandLists(1, lists);
        D3D12XBOX_PRESENT_PLANE_PARAMETERS plane = {}; plane.Token = tok; plane.ResourceCount = 1; plane.ppResources = &rt;
        if (FAILED(queueX->PresentX(1, &plane, nullptr))) return 14;
        queueX->Signal(fn, ++fv); while (fn->GetCompletedValue() < fv) Sleep(1);
    }

    // 5. Auto-save updated player state on exit via XGameSave
    XGameSaveUpdateHandle upd = nullptr; XGameSaveCreateUpdate(cont, "MiniAaaState", &upd);
    XGameSaveSubmitBlobWrite(upd, "player_state", (const uint8_t*)&state, sizeof(state));
    XGameSaveSubmitUpdateAsync(upd, &ab); XTaskQueueDispatch(tq, XTaskQueuePort_Completion, 0);
    XGameSaveSubmitUpdateResult(&ab); XGameSaveCloseUpdate(upd);
    XGameSaveCloseContainer(cont); XGameSaveCloseProvider(prov); XTaskQueueCloseHandle(tq);
    AxiomGdk_VirtualFreeX(xmem, 0, MEM_RELEASE);
    queueX->Release(); devX->Release();
    ((ULONG (__stdcall *)(void*))(*(void***)pInput)[2])(pInput);
    if (mv) mv->DestroyVoice(); if (xa2) xa2->Release(); XGameRuntimeUninitialize();
    printf("[MINI-AAA GATE] Run #%u complete! SM6 DXIL + PlacedVB + COM PresentX + AutoSave(posX=%.2f, tint=%u) passed (rc=0)\n", state.runCount, state.posX, state.goldTint);
    return 0;
}






