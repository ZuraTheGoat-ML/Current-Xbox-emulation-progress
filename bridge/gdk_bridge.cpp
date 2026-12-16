#include "XGameRuntimeInit.h"
#include "GameInput.h"
#include "d3d12_xs.h"
#include <stdio.h>

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

static volatile LONG   g_RuntimeRefCount = 0;
static volatile LONG64 g_GdkFrameToken   = 0;
static volatile LONG   g_EventScheduled  = 0;
static UINT            g_IntervalUs      = D3D12XBOX_FRAME_INTERVAL_60_HZ;
static HANDLE          g_HighResTimer    = NULL;

static HWND                       g_PresentHwnd    = NULL;
static IDXGISwapChain3*           g_SwapChain      = nullptr;
static ID3D12Resource*            g_SwapBuffers[2] = {};
static ID3D12CommandAllocator*    g_CopyAlloc      = nullptr;
static ID3D12GraphicsCommandList* g_CopyList       = nullptr;
static ID3D12Fence*               g_CopyFence      = nullptr;
static UINT64                     g_CopyFenceVal   = 0;
static UINT                       g_SwapW = 0, g_SwapH = 0;

static HMODULE LoadAxiomRuntimeDll(const char* dllName) {
    HMODULE hMod = GetModuleHandleA(dllName);
    if (hMod) return hMod;
    char path[MAX_PATH] = {};
    sprintf_s(path, "D:\\axiom-proof\\build\\%s", dllName);
    return LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
}

static void CleanupPresentSwapChain(void) {
    if (g_CopyFence)   { g_CopyFence->Release();   g_CopyFence = nullptr; }
    if (g_CopyList)    { g_CopyList->Release();    g_CopyList = nullptr; }
    if (g_CopyAlloc)   { g_CopyAlloc->Release();   g_CopyAlloc = nullptr; }
    for (int i = 0; i < 2; ++i) if (g_SwapBuffers[i]) { g_SwapBuffers[i]->Release(); g_SwapBuffers[i] = nullptr; }
    if (g_SwapChain)   { g_SwapChain->Release();   g_SwapChain = nullptr; }
    if (g_PresentHwnd) { DestroyWindow(g_PresentHwnd); g_PresentHwnd = NULL; }
    g_SwapW = g_SwapH = 0;
}

static HRESULT EnsurePresentSwapChain(ID3D12CommandQueue* queue, ID3D12Resource* srcTex) {
    D3D12_RESOURCE_DESC sd = srcTex->GetDesc();
    UINT w = (UINT)sd.Width, h = sd.Height;
    if (g_SwapChain && g_SwapW == w && g_SwapH == h) return S_OK;
    CleanupPresentSwapChain();

    ID3D12Device* dev = nullptr;
    HRESULT h1 = queue->GetDevice(IID_PPV_ARGS(&dev)); if (FAILED(h1) || !dev) { printf("Step1 GetDevice=0x%08lX\n", h1); return E_FAIL; }

    WNDCLASSA wc = {}; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = GetModuleHandleA(NULL); wc.lpszClassName = "AxiomGdkPresentWnd";
    RegisterClassA(&wc);
    RECT rc = { 0, 0, (LONG)w, (LONG)h };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_PresentHwnd = CreateWindowExA(0, wc.lpszClassName, "AXIOM PresentX Live Window", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                    CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, wc.hInstance, NULL);
    if (!g_PresentHwnd) { printf("Step2 CreateWindow=%lu\n", GetLastError()); dev->Release(); return E_FAIL; }

    IDXGIFactory4* fac = nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&fac)))) { printf("Step3 CreateFac failed\n"); dev->Release(); return E_FAIL; }
    DXGI_SWAP_CHAIN_DESC1 scd = {};
    scd.Width = w; scd.Height = h; scd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.SampleDesc.Count = 1; scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount = 2; scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    IDXGISwapChain1* sc1 = nullptr;
    ID3D12CommandQueue* realQ = *(ID3D12CommandQueue**)((uint8_t*)queue + sizeof(void*)); HRESULT hr = fac->CreateSwapChainForHwnd(realQ, g_PresentHwnd, &scd, nullptr, nullptr, &sc1);
    fac->Release();
    if (FAILED(hr) || !sc1) { dev->Release(); return hr; }
    sc1->QueryInterface(IID_PPV_ARGS(&g_SwapChain));
    sc1->Release();

    for (UINT i = 0; i < 2; ++i) g_SwapChain->GetBuffer(i, IID_PPV_ARGS(&g_SwapBuffers[i]));
    dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_CopyAlloc));
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_CopyAlloc, nullptr, IID_PPV_ARGS(&g_CopyList));
    g_CopyList->Close();
    dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_CopyFence));
    dev->Release();
    g_SwapW = w; g_SwapH = h;
    return S_OK;
}

HRESULT AXIOM_GDK_CALL XGameRuntimeInitialize(void) {
    HMODULE hRt = LoadAxiomRuntimeDll("xgameruntime.dll");
    typedef HRESULT (AXIOM_GDK_CALL *PFN_Init)(void);
    PFN_Init fn = hRt ? (PFN_Init)GetProcAddress(hRt, "XGameRuntimeInitialize") : nullptr;
    InterlockedIncrement(&g_RuntimeRefCount);
    return fn ? fn() : S_OK;
}

void AXIOM_GDK_CALL XGameRuntimeUninitialize(void) {
    if (InterlockedDecrement(&g_RuntimeRefCount) <= 0) {
        InterlockedExchange(&g_RuntimeRefCount, 0);
        CleanupPresentSwapChain();
        if (g_HighResTimer) { CloseHandle(g_HighResTimer); g_HighResTimer = NULL; }
    }
    HMODULE hRt = GetModuleHandleA("xgameruntime.dll");
    typedef void (AXIOM_GDK_CALL *PFN_Uninit)(void);
    PFN_Uninit fn = hRt ? (PFN_Uninit)GetProcAddress(hRt, "XGameRuntimeUninitialize") : nullptr;
    if (fn) fn();
}

HRESULT AXIOM_GDK_CALL GameInputCreate(IGameInput** gameInput) {
    if (!gameInput) return E_INVALIDARG;
    *gameInput = nullptr;
    HMODULE hGi = LoadAxiomRuntimeDll("gameinput.dll");
    typedef HRESULT (AXIOM_GDK_CALL *PFN_GiCreate)(IGameInput**);
    PFN_GiCreate fn = hGi ? (PFN_GiCreate)GetProcAddress(hGi, "GameInputCreate") : nullptr;
    return fn ? fn(gameInput) : E_NOTIMPL;
}

HRESULT AXIOM_GDK_CALL D3D12XboxCreateDevice(IUnknown* pAdapter, const D3D12XBOX_CREATE_DEVICE_PARAMETERS* pParams, REFIID riid, void** ppDevice) {
    if (!ppDevice) return E_INVALIDARG;
    *ppDevice = nullptr;
    HMODULE hD3D = LoadAxiomRuntimeDll("d3d12_x.dll");
    typedef HRESULT (AXIOM_GDK_CALL *PFN_XboxDev)(IUnknown*, const D3D12XBOX_CREATE_DEVICE_PARAMETERS*, REFIID, void**);
    PFN_XboxDev fn = hD3D ? (PFN_XboxDev)GetProcAddress(hD3D, "D3D12XboxCreateDevice") : nullptr;
    if (fn) return fn(pAdapter, pParams, riid, ppDevice);
    typedef HRESULT (AXIOM_GDK_CALL *PFN_D3D12Create)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
    PFN_D3D12Create fnBase = hD3D ? (PFN_D3D12Create)GetProcAddress(hD3D, "D3D12CreateDevice") : nullptr;
    return fnBase ? fnBase(pAdapter, D3D_FEATURE_LEVEL_11_0, riid, ppDevice) : E_NOTIMPL;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_SetFrameIntervalX(ID3D12Device* dev, IDXGIOutput*, UINT intervalUs, UINT, UINT) {
    if (!dev || intervalUs == 0) return E_INVALIDARG;
    g_IntervalUs = intervalUs;
    if (!g_HighResTimer) {
        g_HighResTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!g_HighResTimer) g_HighResTimer = CreateWaitableTimerW(NULL, TRUE, NULL);
    }
    return g_HighResTimer ? S_OK : E_FAIL;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_ScheduleFrameEventX(ID3D12Device* dev, UINT, UINT64 offsetUs, void*, UINT) {
    if (!dev) return E_INVALIDARG;
    if (!g_HighResTimer) {
        HRESULT hr = AxiomGdk_SetFrameIntervalX(dev, nullptr, g_IntervalUs, 1, 0);
        if (FAILED(hr)) { printf("PresentX EnsureSwapChain failed hr=0x%08lX\n", hr); return hr; }
    }
    UINT64 waitUs = offsetUs ? offsetUs : (UINT64)g_IntervalUs;
    LARGE_INTEGER due; due.QuadPart = -(LONGLONG)(waitUs * 10ULL);
    if (!SetWaitableTimer(g_HighResTimer, &due, 0, NULL, NULL, FALSE)) return E_FAIL;
    InterlockedExchange(&g_EventScheduled, 1);
    return S_OK;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_WaitFrameEventX(ID3D12Device* dev, UINT, UINT timeoutMs, void*, UINT, D3D12XBOX_FRAME_PIPELINE_TOKEN* outToken) {
    if (!dev || !outToken) return E_INVALIDARG;
    *outToken = D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL;
    if (!InterlockedCompareExchange(&g_EventScheduled, 0, 1)) {
        HRESULT hr = AxiomGdk_ScheduleFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0);
        if (FAILED(hr)) { printf("PresentX EnsureSwapChain failed hr=0x%08lX\n", hr); return hr; }
        InterlockedExchange(&g_EventScheduled, 0);
    }
    DWORD r = WaitForSingleObject(g_HighResTimer, timeoutMs);
    if (r == WAIT_TIMEOUT) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (r != WAIT_OBJECT_0) return E_FAIL;
    *outToken = (D3D12XBOX_FRAME_PIPELINE_TOKEN)InterlockedIncrement64(&g_GdkFrameToken);
    return S_OK;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_PresentX(ID3D12CommandQueue* queue, UINT planeCount, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* planes, const D3D12XBOX_PRESENT_PARAMETERS*) {
    if (!queue) return E_INVALIDARG;
    if (planeCount > 0 && !planes) return E_INVALIDARG;
    if (planeCount == 0 || !planes->ppResources || !planes->ppResources[0]) return S_OK;

    ID3D12Resource* src = planes->ppResources[0];
    HRESULT hr = EnsurePresentSwapChain(queue, src);
    if (FAILED(hr)) { printf("PresentX EnsureSwapChain failed hr=0x%08lX\n", hr); return hr; }

    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }

    UINT idx = g_SwapChain->GetCurrentBackBufferIndex();
    ID3D12Resource* dst = g_SwapBuffers[idx];

    g_CopyAlloc->Reset();
    g_CopyList->Reset(g_CopyAlloc, nullptr);

    D3D12_RESOURCE_BARRIER bPre[2] = {};
    bPre[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bPre[0].Transition = { src, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE };
    bPre[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bPre[1].Transition = { dst, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_DEST };
    g_CopyList->ResourceBarrier(2, bPre);

    g_CopyList->CopyResource(dst, src);

    D3D12_RESOURCE_BARRIER bPost[2] = {};
    bPost[0].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bPost[0].Transition = { src, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET };
    bPost[1].Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bPost[1].Transition = { dst, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PRESENT };
    g_CopyList->ResourceBarrier(2, bPost);

    if (FAILED(g_CopyList->Close())) return E_FAIL;
    ID3D12CommandList* lists[1] = { g_CopyList };
    ID3D12CommandQueue* realQ = *(ID3D12CommandQueue**)((uint8_t*)queue + sizeof(void*)); realQ->ExecuteCommandLists(1, lists);
    realQ->Signal(g_CopyFence, ++g_CopyFenceVal);
    while (g_CopyFence->GetCompletedValue() < g_CopyFenceVal) Sleep(0);

    return g_SwapChain->Present(0, 0);
}






class BridgeCommandQueueX final : public IAxiomD3D12CommandQueueX {
public:
    ID3D12CommandQueue* inner;
    BridgeCommandQueueX(ID3D12CommandQueue* q) : inner(q) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown)) { *b = this; AddRef(); return S_OK; } return inner->QueryInterface(a, b); }
    ULONG   STDMETHODCALLTYPE AddRef() override { return inner->AddRef(); }
    ULONG   STDMETHODCALLTYPE Release() override { ULONG r = inner->Release(); if (!r) delete this; return r; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return inner->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return inner->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return inner->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR a) override { return inner->SetName(a); }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID a, void** b) override { return inner->GetDevice(a, b); }
    void    STDMETHODCALLTYPE UpdateTileMappings(ID3D12Resource* a, UINT b, const D3D12_TILED_RESOURCE_COORDINATE* c, const D3D12_TILE_REGION_SIZE* d, ID3D12Heap* e, UINT f, const D3D12_TILE_RANGE_FLAGS* g, const UINT* h, const UINT* i, D3D12_TILE_MAPPING_FLAGS j) override { inner->UpdateTileMappings(a, b, c, d, e, f, g, h, i, j); }
    void    STDMETHODCALLTYPE CopyTileMappings(ID3D12Resource* a, const D3D12_TILED_RESOURCE_COORDINATE* b, ID3D12Resource* c, const D3D12_TILED_RESOURCE_COORDINATE* d, const D3D12_TILE_REGION_SIZE* e, D3D12_TILE_MAPPING_FLAGS f) override { inner->CopyTileMappings(a, b, c, d, e, f); }
    void    STDMETHODCALLTYPE ExecuteCommandLists(UINT n, ID3D12CommandList* const* l) override { inner->ExecuteCommandLists(n, l); }
    void    STDMETHODCALLTYPE SetMarker(UINT a, const void* b, UINT c) override { inner->SetMarker(a, b, c); }
    void    STDMETHODCALLTYPE BeginEvent(UINT a, const void* b, UINT c) override { inner->BeginEvent(a, b, c); }
    void    STDMETHODCALLTYPE EndEvent() override { inner->EndEvent(); }
    HRESULT STDMETHODCALLTYPE Signal(ID3D12Fence* a, UINT64 b) override { return inner->Signal(a, b); }
    HRESULT STDMETHODCALLTYPE Wait(ID3D12Fence* a, UINT64 b) override { return inner->Wait(a, b); }
    HRESULT STDMETHODCALLTYPE GetTimestampFrequency(UINT64* a) override { return inner->GetTimestampFrequency(a); }
    HRESULT STDMETHODCALLTYPE GetClockCalibration(UINT64* a, UINT64* b) override { return inner->GetClockCalibration(a, b); }
    D3D12_COMMAND_QUEUE_DESC* STDMETHODCALLTYPE GetDesc(D3D12_COMMAND_QUEUE_DESC* o) override { return inner->GetDesc(o); }
    HRESULT STDMETHODCALLTYPE PresentX(UINT c, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* p, const D3D12XBOX_PRESENT_PARAMETERS* x) override { return AxiomGdk_PresentX(inner, c, p, x); }
    HRESULT STDMETHODCALLTYPE SuspendX(UINT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE ResumeX(void) override { return S_OK; }
};

class BridgeDeviceX final : public IAxiomD3D12DeviceX {
public:
    ID3D12Device* inner;
    BridgeDeviceX(ID3D12Device* d) : inner(d) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown) || IsEqualIID(a, IID_ID3D12Device)) { *b = this; AddRef(); return S_OK; } return inner->QueryInterface(a, b); }
    ULONG   STDMETHODCALLTYPE AddRef() override { return inner->AddRef(); }
    ULONG   STDMETHODCALLTYPE Release() override { ULONG r = inner->Release(); if (!r) delete this; return r; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return inner->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return inner->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return inner->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR a) override { return inner->SetName(a); }
    UINT    STDMETHODCALLTYPE GetNodeCount() override { return inner->GetNodeCount(); }
    HRESULT STDMETHODCALLTYPE CreateCommandQueue(const D3D12_COMMAND_QUEUE_DESC* a, REFIID b, void** c) override { ID3D12CommandQueue* rq = nullptr; HRESULT hr = inner->CreateCommandQueue(a, b, (void**)&rq); if (SUCCEEDED(hr) && rq && c) *c = new BridgeCommandQueueX(rq); return hr; }
    HRESULT STDMETHODCALLTYPE CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE a, REFIID b, void** c) override { return inner->CreateCommandAllocator(a, b, c); }
    HRESULT STDMETHODCALLTYPE CreateGraphicsPipelineState(const D3D12_GRAPHICS_PIPELINE_STATE_DESC* a, REFIID b, void** c) override { return inner->CreateGraphicsPipelineState(a, b, c); }
    HRESULT STDMETHODCALLTYPE CreateComputePipelineState(const D3D12_COMPUTE_PIPELINE_STATE_DESC* a, REFIID b, void** c) override { return inner->CreateComputePipelineState(a, b, c); }
    HRESULT STDMETHODCALLTYPE CreateCommandList(UINT m, D3D12_COMMAND_LIST_TYPE t, ID3D12CommandAllocator* a, ID3D12PipelineState* p, REFIID r, void** v) override { return inner->CreateCommandList(m, t, a, p, r, v); }
    HRESULT STDMETHODCALLTYPE CheckFeatureSupport(D3D12_FEATURE a, void* b, UINT c) override { return inner->CheckFeatureSupport(a, b, c); }
    HRESULT STDMETHODCALLTYPE CreateDescriptorHeap(const D3D12_DESCRIPTOR_HEAP_DESC* a, REFIID b, void** c) override { return inner->CreateDescriptorHeap(a, b, c); }
    UINT    STDMETHODCALLTYPE GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE a) override { return inner->GetDescriptorHandleIncrementSize(a); }
    HRESULT STDMETHODCALLTYPE CreateRootSignature(UINT a, const void* b, SIZE_T c, REFIID d, void** e) override { return inner->CreateRootSignature(a, b, c, d, e); }
    void    STDMETHODCALLTYPE CreateConstantBufferView(const D3D12_CONSTANT_BUFFER_VIEW_DESC* a, D3D12_CPU_DESCRIPTOR_HANDLE b) override { inner->CreateConstantBufferView(a, b); }
    void    STDMETHODCALLTYPE CreateShaderResourceView(ID3D12Resource* a, const D3D12_SHADER_RESOURCE_VIEW_DESC* b, D3D12_CPU_DESCRIPTOR_HANDLE c) override { inner->CreateShaderResourceView(a, b, c); }
    void    STDMETHODCALLTYPE CreateUnorderedAccessView(ID3D12Resource* a, ID3D12Resource* b, const D3D12_UNORDERED_ACCESS_VIEW_DESC* c, D3D12_CPU_DESCRIPTOR_HANDLE d) override { inner->CreateUnorderedAccessView(a, b, c, d); }
    void    STDMETHODCALLTYPE CreateRenderTargetView(ID3D12Resource* a, const D3D12_RENDER_TARGET_VIEW_DESC* b, D3D12_CPU_DESCRIPTOR_HANDLE c) override { inner->CreateRenderTargetView(a, b, c); }
    void    STDMETHODCALLTYPE CreateDepthStencilView(ID3D12Resource* a, const D3D12_DEPTH_STENCIL_VIEW_DESC* b, D3D12_CPU_DESCRIPTOR_HANDLE c) override { inner->CreateDepthStencilView(a, b, c); }
    void    STDMETHODCALLTYPE CreateSampler(const D3D12_SAMPLER_DESC* a, D3D12_CPU_DESCRIPTOR_HANDLE b) override { inner->CreateSampler(a, b); }
    void    STDMETHODCALLTYPE CopyDescriptors(UINT a, const D3D12_CPU_DESCRIPTOR_HANDLE* b, const UINT* c, UINT d, const D3D12_CPU_DESCRIPTOR_HANDLE* e, const UINT* f, D3D12_DESCRIPTOR_HEAP_TYPE g) override { inner->CopyDescriptors(a, b, c, d, e, f, g); }
    void    STDMETHODCALLTYPE CopyDescriptorsSimple(UINT a, D3D12_CPU_DESCRIPTOR_HANDLE b, D3D12_CPU_DESCRIPTOR_HANDLE c, D3D12_DESCRIPTOR_HEAP_TYPE d) override { inner->CopyDescriptorsSimple(a, b, c, d); }
    D3D12_RESOURCE_ALLOCATION_INFO* STDMETHODCALLTYPE GetResourceAllocationInfo(D3D12_RESOURCE_ALLOCATION_INFO* o, UINT a, UINT b, const D3D12_RESOURCE_DESC* c) override { return inner->GetResourceAllocationInfo(o, a, b, c); }
    D3D12_HEAP_PROPERTIES* STDMETHODCALLTYPE GetCustomHeapProperties(D3D12_HEAP_PROPERTIES* o, UINT a, D3D12_HEAP_TYPE b) override { return inner->GetCustomHeapProperties(o, a, b); }
    HRESULT STDMETHODCALLTYPE CreateCommittedResource(const D3D12_HEAP_PROPERTIES* a, D3D12_HEAP_FLAGS b, const D3D12_RESOURCE_DESC* c, D3D12_RESOURCE_STATES d, const D3D12_CLEAR_VALUE* e, REFIID f, void** g) override { return inner->CreateCommittedResource(a, b, c, d, e, f, g); }
    HRESULT STDMETHODCALLTYPE CreateHeap(const D3D12_HEAP_DESC* a, REFIID b, void** c) override { return inner->CreateHeap(a, b, c); }
    HRESULT STDMETHODCALLTYPE CreatePlacedResource(ID3D12Heap* a, UINT64 b, const D3D12_RESOURCE_DESC* c, D3D12_RESOURCE_STATES d, const D3D12_CLEAR_VALUE* e, REFIID f, void** g) override { return inner->CreatePlacedResource(a, b, c, d, e, f, g); }
    HRESULT STDMETHODCALLTYPE CreateReservedResource(const D3D12_RESOURCE_DESC* a, D3D12_RESOURCE_STATES b, const D3D12_CLEAR_VALUE* c, REFIID d, void** e) override { return inner->CreateReservedResource(a, b, c, d, e); }
    HRESULT STDMETHODCALLTYPE CreateSharedHandle(ID3D12DeviceChild* a, const SECURITY_ATTRIBUTES* b, DWORD c, LPCWSTR d, HANDLE* e) override { return inner->CreateSharedHandle(a, b, c, d, e); }
    HRESULT STDMETHODCALLTYPE OpenSharedHandle(HANDLE a, REFIID b, void** c) override { return inner->OpenSharedHandle(a, b, c); }
    HRESULT STDMETHODCALLTYPE OpenSharedHandleByName(LPCWSTR a, DWORD b, HANDLE* c) override { return inner->OpenSharedHandleByName(a, b, c); }
    HRESULT STDMETHODCALLTYPE MakeResident(UINT a, ID3D12Pageable* const* b) override { return inner->MakeResident(a, b); }
    HRESULT STDMETHODCALLTYPE Evict(UINT a, ID3D12Pageable* const* b) override { return inner->Evict(a, b); }
    HRESULT STDMETHODCALLTYPE CreateFence(UINT64 a, D3D12_FENCE_FLAGS b, REFIID c, void** d) override { return inner->CreateFence(a, b, c, d); }
    HRESULT STDMETHODCALLTYPE GetDeviceRemovedReason() override { return inner->GetDeviceRemovedReason(); }
    void    STDMETHODCALLTYPE GetCopyableFootprints(const D3D12_RESOURCE_DESC* a, UINT b, UINT c, UINT64 d, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* e, UINT* f, UINT64* g, UINT64* h) override { inner->GetCopyableFootprints(a, b, c, d, e, f, g, h); }
    HRESULT STDMETHODCALLTYPE CreateQueryHeap(const D3D12_QUERY_HEAP_DESC* a, REFIID b, void** c) override { return inner->CreateQueryHeap(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetStablePowerState(BOOL a) override { return inner->SetStablePowerState(a); }
    HRESULT STDMETHODCALLTYPE CreateCommandSignature(const D3D12_COMMAND_SIGNATURE_DESC* a, ID3D12RootSignature* b, REFIID c, void** d) override { return inner->CreateCommandSignature(a, b, c, d); }
    void    STDMETHODCALLTYPE GetResourceTiling(ID3D12Resource* a, UINT* b, D3D12_PACKED_MIP_INFO* c, D3D12_TILE_SHAPE* d, UINT* e, UINT f, D3D12_SUBRESOURCE_TILING* g) override { inner->GetResourceTiling(a, b, c, d, e, f, g); }
    LUID*   STDMETHODCALLTYPE GetAdapterLuid(LUID* o) override { return inner->GetAdapterLuid(o); }
    HRESULT STDMETHODCALLTYPE SetFrameIntervalX(IDXGIOutput* o, UINT i, UINT p, UINT f) override { return AxiomGdk_SetFrameIntervalX(inner, o, i, p, f); }
    HRESULT STDMETHODCALLTYPE ScheduleFrameEventX(UINT e, UINT64 o, void* c, UINT f) override { return AxiomGdk_ScheduleFrameEventX(inner, e, o, c, f); }
    HRESULT STDMETHODCALLTYPE WaitFrameEventX(UINT e, UINT t, void* c, UINT f, D3D12XBOX_FRAME_PIPELINE_TOKEN* k) override { return AxiomGdk_WaitFrameEventX(inner, e, t, c, f, k); }
};

extern "C" HRESULT __stdcall AxiomGdk_CreateDeviceX_COM(IAxiomD3D12DeviceX** ppDevice) {
    if (!ppDevice) return E_INVALIDARG;
    ID3D12Device* base = nullptr;
    HRESULT hr = D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&base));
    if (FAILED(hr) || !base) return hr;
    *ppDevice = new BridgeDeviceX(base);
    return S_OK;
}


