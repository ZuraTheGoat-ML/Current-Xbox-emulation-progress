#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

// ============================================================================
// AXIOM-1.3B Hardware ID3D12GraphicsCommandList Recording & Present Engine
// Translates per-frame Xbox D3D12_X command recording -> PC GPU Execution
// ============================================================================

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

// --- 1. D3D12X_BeginFrameRecording: Reset command allocator and command list for a new GPU frame ---
// Step 1: If !eng || !eng->cmdAllocator || !eng->cmdList return E_INVALIDARG
// Step 2: Call HRESULT hr = eng->cmdAllocator->Reset(); if FAILED(hr) return hr
// Step 3: Return eng->cmdList->Reset(eng->cmdAllocator, nullptr)
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_BeginFrameRecording(GpuFrameEngine* eng) {
    if (!eng || !eng->cmdAllocator || !eng->cmdList) return E_INVALIDARG;
    
    // Reset command allocator and command list for a new GPU frame.
    HRESULT hr = eng->cmdAllocator->Reset();
    if (FAILED(hr)) return hr;
    
    return eng->cmdList->Reset(eng->cmdAllocator, nullptr);
}

// --- 2. D3D12X_RecordClearBackbuffer: Transition backbuffer PRESENT->RENDER_TARGET, issue ClearRenderTargetView, and transition back ---
// Step 1: If !eng || !eng->cmdList || !eng->rtvHeap || !rgbaColor return E_INVALIDARG
// Step 2: Get uint32_t idx = eng->swapChain ? eng->swapChain->GetCurrentBackBufferIndex() : 0; verify eng->renderTargets[idx] != nullptr else return E_FAIL
// Step 3: Fill D3D12_RESOURCE_BARRIER b = {} (Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION, Transition.pResource = eng->renderTargets[idx], Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT, Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET, Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES), call eng->cmdList->ResourceBarrier(1, &b), compute D3D12_CPU_DESCRIPTOR_HANDLE rtv = eng->rtvHeap->GetCPUDescriptorHandleForHeapStart(); rtv.ptr += (SIZE_T)idx * eng->rtvDescriptorSize; call eng->cmdList->ClearRenderTargetView(rtv, rgbaColor, 0, nullptr), swap StateBefore/StateAfter back to PRESENT, call eng->cmdList->ResourceBarrier(1, &b), and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_RecordClearBackbuffer(GpuFrameEngine* eng, const float rgbaColor[4]) {
    if (!eng || !eng->cmdList || !eng->rtvHeap || !rgbaColor) return E_INVALIDARG;
    
    uint32_t idx = eng->swapChain ? eng->swapChain->GetCurrentBackBufferIndex() : 0;
    if (!eng->renderTargets[idx]) return E_FAIL;
    
    D3D12_RESOURCE_BARRIER b = {};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = eng->renderTargets[idx];
    b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    
    eng->cmdList->ResourceBarrier(1, &b);
    
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = eng->rtvHeap->GetCPUDescriptorHandleForHeapStart();
    rtv.ptr += (SIZE_T)idx * eng->rtvDescriptorSize;
    
    eng->cmdList->ClearRenderTargetView(rtv, rgbaColor, 0, nullptr);
    
    b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    eng->cmdList->ResourceBarrier(1, &b);
    return S_OK;
}

// --- 3. D3D12X_ExecuteAndPresentFrame: Close command list, submit to ID3D12CommandQueue, and call IDXGISwapChain3::Present ---
// Step 1: If !eng || !eng->cmdList || !eng->cmdQueue || !eng->swapChain return E_INVALIDARG
// Step 2: Call HRESULT hr = eng->cmdList->Close(); if FAILED(hr) return hr
// Step 3: Cast ID3D12CommandList* lists[] = { eng->cmdList }; call eng->cmdQueue->ExecuteCommandLists(1, lists) and return eng->swapChain->Present(1, 0)
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_ExecuteAndPresentFrame(GpuFrameEngine* eng) {
    if (!eng || !eng->cmdList || !eng->cmdQueue || !eng->swapChain) return E_INVALIDARG;
    
    HRESULT hr = eng->cmdList->Close();
    if (FAILED(hr)) return hr;
    
    ID3D12CommandList* lists[] = { eng->cmdList };
    eng->cmdQueue->ExecuteCommandLists(1, lists);
    
    return eng->swapChain->Present(1, 0);
}

