#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdint.h>
#include <stdlib.h>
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

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_CreateHardwareCommandQueue(ID3D12Device* device, ID3D12CommandQueue** outQueue) {
    if (!device || !outQueue) return E_INVALIDARG;
    D3D12_COMMAND_QUEUE_DESC desc = {};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    return device->CreateCommandQueue(&desc, IID_PPV_ARGS(outQueue));
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_CreateHardwareSwapChain(ID3D12CommandQueue* cmdQueue, HWND hwnd, uint32_t width, uint32_t height, IDXGISwapChain3** outSwapChain) {
    if (!cmdQueue || !hwnd || width == 0 || height == 0 || !outSwapChain) return E_INVALIDARG;

    IDXGIFactory4* factory = nullptr;
    HRESULT hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
    if (FAILED(hr)) return hr;

    DXGI_SWAP_CHAIN_DESC1 sd = {};
    sd.Width = width;
    sd.Height = height;
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    IDXGISwapChain1* sc1 = nullptr;
    hr = factory->CreateSwapChainForHwnd(cmdQueue, hwnd, &sd, nullptr, nullptr, &sc1);
    if (SUCCEEDED(hr) && sc1) {
        hr = sc1->QueryInterface(IID_PPV_ARGS(outSwapChain));
        sc1->Release();
    }
    factory->Release();
    return hr;
}

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_WaitForGpuFence(HardwareRenderContext* ctx) {
    if (!ctx || !ctx->cmdQueue || !ctx->fence) return E_INVALIDARG;
    const uint64_t targetVal = ++ctx->fenceValue;
    HRESULT hr = ctx->cmdQueue->Signal(ctx->fence, targetVal);
    if (FAILED(hr)) return hr;

    if (ctx->fence->GetCompletedValue() < targetVal) {
        ctx->fence->SetEventOnCompletion(targetVal, ctx->fenceEvent);
        WaitForSingleObject(ctx->fenceEvent, INFINITE);
    }
    return S_OK;
}
