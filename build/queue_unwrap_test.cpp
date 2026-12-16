#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

int main() {
    ID3D12Device* dev = nullptr;
    D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));

    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12CommandQueue* q = nullptr; dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q));
    ID3D12CommandAllocator* a = nullptr; dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a));
    ID3D12GraphicsCommandList* cmd = nullptr; dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, a, nullptr, IID_PPV_ARGS(&cmd));
    ID3D12Fence* f = nullptr; dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&f));

    cmd->Close();
    ID3D12CommandList* lists[1] = { cmd };
    q->ExecuteCommandLists(1, lists); // Unwraps AxiomCmdList* -> real driver ID3D12CommandList*!
    HRESULT hrSig = q->Signal(f, 1);
    while (f->GetCompletedValue() < 1) Sleep(1);

    printf("[PHASE 4 QUEUE] AxiomCommandQueue::ExecuteCommandLists Unwrap HR=0x%08lX | GPU Fence CompletedValue=%llu\n",
           hrSig, f->GetCompletedValue());
    return 0;
}
