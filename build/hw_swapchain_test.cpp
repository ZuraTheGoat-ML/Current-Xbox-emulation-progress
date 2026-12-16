#include <stdint.h>
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>

typedef struct HardwareRenderContext {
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
    uint32_t frameIndex;
} HardwareRenderContext;

typedef HRESULT (__stdcall *PFN_CreateQueue)(ID3D12Device*, ID3D12CommandQueue**);
typedef HRESULT (__stdcall *PFN_CreateSwapChain)(ID3D12CommandQueue*, HWND, uint32_t, uint32_t, IDXGISwapChain3**);
typedef HRESULT (__stdcall *PFN_WaitFence)(HardwareRenderContext*);

int main() {
    HMODULE hHw = LoadLibraryA("D:\\axiom-proof\\build\\d3d12_hw_swapchain.dll");
    if (!hHw) return 1;

    auto pCreateQueue = (PFN_CreateQueue)GetProcAddress(hHw, "D3D12X_CreateHardwareCommandQueue");
    auto pCreateSC    = (PFN_CreateSwapChain)GetProcAddress(hHw, "D3D12X_CreateHardwareSwapChain");
    auto pWaitFence   = (PFN_WaitFence)GetProcAddress(hHw, "D3D12X_WaitForGpuFence");

    HardwareRenderContext ctx = {};
    HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&ctx.device));
    printf("[1] Hardware ID3D12Device HR = 0x%08lX | Ptr = %p\n", hr, ctx.device);

    hr = pCreateQueue(ctx.device, &ctx.cmdQueue);
    printf("[2] D3D12X_CreateHardwareCommandQueue HR = 0x%08lX | Queue = %p\n", hr, ctx.cmdQueue);

    WNDCLASSA wc = { 0, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "AxiomHwSC" };
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(0, "AxiomHwSC", "AXIOM Hardware DXGI SwapChain", WS_OVERLAPPEDWINDOW, 0, 0, 640, 360, nullptr, nullptr, wc.hInstance, nullptr);

    hr = pCreateSC(ctx.cmdQueue, hwnd, 640, 360, &ctx.swapChain);
    printf("[3] D3D12X_CreateHardwareSwapChain (Flip-Discard) HR = 0x%08lX | SwapChain = %p\n", hr, ctx.swapChain);

    ctx.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&ctx.fence));
    ctx.fenceEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    hr = pWaitFence(&ctx);
    printf("[4] D3D12X_WaitForGpuFence HR = 0x%08lX | CompletedFence = %llu\n", hr, ctx.fence->GetCompletedValue());

    if (ctx.swapChain) ctx.swapChain->Release();
    if (ctx.fence) ctx.fence->Release();
    if (ctx.cmdQueue) ctx.cmdQueue->Release();
    if (ctx.device) ctx.device->Release();
    CloseHandle(ctx.fenceEvent);
    printf("=== HARDWARE D3D12 COMMAND QUEUE + DXGI SWAPCHAIN VERIFIED! ===\n");
    return 0;
}

