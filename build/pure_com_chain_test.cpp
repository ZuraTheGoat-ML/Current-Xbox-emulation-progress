#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);

int main() {
    ID3D12Device* dev = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));

    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12CommandQueue* queue = nullptr;
    HRESULT hQ = dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue));

    ID3D12CommandAllocator* alloc = nullptr;
    HRESULT hA = dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));

    ID3D12GraphicsCommandList* cmd = nullptr;
    HRESULT hC = dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&cmd));

    D3D12_HEAP_DESC hd = { 65536, { D3D12_HEAP_TYPE_DEFAULT }, 0, (D3D12_HEAP_FLAGS)(0x80000000 | D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS) };
    ID3D12Heap* heap = nullptr;
    HRESULT hH = dev->CreateHeap(&hd, IID_PPV_ARGS(&heap));

    ID3D12Fence* fence = nullptr;
    HRESULT hF = dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));

    // Issue Xbox-tainted ResourceBarrier directly on the auto-wrapped cmdProxy returned by CreateCommandList!
    D3D12_RESOURCE_DESC bd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 4096, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* res = nullptr;
    dev->CreatePlacedResource(heap, 0, &bd, (D3D12_RESOURCE_STATES)0x80000000, nullptr, IID_PPV_ARGS(&res));

    D3D12_RESOURCE_BARRIER bar = {}; bar.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bar.Transition = { res, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, (D3D12_RESOURCE_STATES)0x80000000, (D3D12_RESOURCE_STATES)(0x80000000 | D3D12_RESOURCE_STATE_COPY_DEST) };
    cmd->ResourceBarrier(1, &bar);

    printf("[PURE COM ABI] Queue=0x%08lX | Alloc=0x%08lX | AutoWrappedCmdList=0x%08lX | Heap=0x%08lX | Fence=0x%08lX\n",
           hQ, hA, hC, hH, hF);
    return 0;
}
