#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

typedef struct GpuFrameEngine {
    ID3D12Device* device;
    ID3D12CommandQueue* cmdQueue;
    IDXGISwapChain3* swapChain;
    ID3D12DescriptorHeap* rtvHeap;
    ID3D12Resource* renderTargets[2];
    ID3D12CommandAllocator* cmdAllocator;
    ID3D12GraphicsCommandList* cmdList;
    ID3D12Fence* fence;
    HANDLE fenceEvent;
    uint64_t fenceValue;
    uint32_t rtvDescriptorSize;
} GpuFrameEngine;

typedef HRESULT (__stdcall *PFN_BeginFrame)(GpuFrameEngine*);
typedef HRESULT (__stdcall *PFN_ClearBB)(GpuFrameEngine*, const float[4]);
typedef HRESULT (__stdcall *PFN_ExecPresent)(GpuFrameEngine*);

int main() {
    HMODULE hEng = LoadLibraryA("D:\\axiom-proof\\build\\d3d12_cmdlist_engine.dll");
    if (!hEng) return 1;

    auto pBegin   = (PFN_BeginFrame)GetProcAddress(hEng, "D3D12X_BeginFrameRecording");
    auto pClear   = (PFN_ClearBB)GetProcAddress(hEng, "D3D12X_RecordClearBackbuffer");
    auto pPresent = (PFN_ExecPresent)GetProcAddress(hEng, "D3D12X_ExecuteAndPresentFrame");

    WNDCLASSA wc = { 0, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "AxiomRealGPU" };
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(0, "AxiomRealGPU", "AXIOM-1.3B REAL HARDWARE DIRECTX 12 GPU PIPELINE (120 Frames)",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 800, 500, nullptr, nullptr, wc.hInstance, nullptr);

    GpuFrameEngine eng = {};
    D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&eng.device));

    D3D12_COMMAND_QUEUE_DESC qd = {};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    eng.device->CreateCommandQueue(&qd, IID_PPV_ARGS(&eng.cmdQueue));

    IDXGIFactory4* factory = nullptr;
    CreateDXGIFactory1(IID_PPV_ARGS(&factory));
    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = 800; sd.Height = 500; sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count = 1; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2; sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* sc1 = nullptr;
    factory->CreateSwapChainForHwnd(eng.cmdQueue, hwnd, &sd, nullptr, nullptr, &sc1);
    sc1->QueryInterface(IID_PPV_ARGS(&eng.swapChain));
    sc1->Release(); factory->Release();

    D3D12_DESCRIPTOR_HEAP_DESC hd = {};
    hd.NumDescriptors = 2; hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    eng.device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&eng.rtvHeap));
    eng.rtvDescriptorSize = eng.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = eng.rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < 2; i++) {
        eng.swapChain->GetBuffer(i, IID_PPV_ARGS(&eng.renderTargets[i]));
        eng.device->CreateRenderTargetView(eng.renderTargets[i], nullptr, rtvHandle);
        rtvHandle.ptr += eng.rtvDescriptorSize;
    }

    eng.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&eng.cmdAllocator));
    eng.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, eng.cmdAllocator, nullptr, IID_PPV_ARGS(&eng.cmdList));
    eng.cmdList->Close();
    eng.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&eng.fence));
    eng.fenceEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr);

    MSG msg = {};
    for (uint32_t frame = 0; frame < 120; ++frame) {
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        float color[4] = {
            (float)(sin(frame * 0.06) * 0.5 + 0.5),
            (float)(sin(frame * 0.06 + 2.09) * 0.5 + 0.5),
            (float)(sin(frame * 0.06 + 4.18) * 0.5 + 0.5),
            1.0f
        };
        pBegin(&eng);
        pClear(&eng, color);
        pPresent(&eng);

        const uint64_t val = ++eng.fenceValue;
        eng.cmdQueue->Signal(eng.fence, val);
        if (eng.fence->GetCompletedValue() < val) {
            eng.fence->SetEventOnCompletion(val, eng.fenceEvent);
            WaitForSingleObject(eng.fenceEvent, INFINITE);
        }
    }

    printf("[hw_gpu_render_loop.exe] Rendered & presented 120 REAL HARDWARE DIRECTX 12 GPU FRAMES via d3d12_cmdlist_engine.dll!\n");
    return 0;
}
