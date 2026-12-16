#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    ID3D12Debug* dbg = nullptr;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg))) && dbg) dbg->EnableDebugLayer();

    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev))) || !dev) return 1;

    ID3D12InfoQueue* iq = nullptr;
    dev->QueryInterface(IID_PPV_ARGS(&iq));
    if (iq) iq->ClearStoredMessages();

    D3D12_HEAP_DESC hd = { 65536, { D3D12_HEAP_TYPE_DEFAULT }, 0, (D3D12_HEAP_FLAGS)(0x80000000 | D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS) };
    ID3D12Heap* heap = nullptr;
    if (FAILED(dev->CreateHeap(&hd, IID_PPV_ARGS(&heap)))) return 2;

    D3D12_RESOURCE_DESC bd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 4096, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, (D3D12_TEXTURE_LAYOUT)0x104, (D3D12_RESOURCE_FLAGS)0x80000000 };
    ID3D12Resource* res = nullptr;
    if (FAILED(dev->CreatePlacedResource(heap, 0, &bd, (D3D12_RESOURCE_STATES)0x80000000, nullptr, IID_PPV_ARGS(&res)))) return 3;

    ID3D12CommandAllocator* al = nullptr; ID3D12GraphicsCommandList* cmd = nullptr;
    if (FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&al)))) return 4;
    if (FAILED(dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, al, nullptr, IID_PPV_ARGS(&cmd)))) return 5;

    D3D12_RESOURCE_BARRIER bar = {}; bar.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    bar.Transition = { res, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, (D3D12_RESOURCE_STATES)0x80000000, (D3D12_RESOURCE_STATES)(0x80000000 | D3D12_RESOURCE_STATE_COPY_DEST) };
    cmd->ResourceBarrier(1, &bar);
    if (FAILED(cmd->Close())) return 6;

    UINT64 msgs = iq ? iq->GetNumStoredMessages() : 0;
    printf("[D3D12 DEBUG GATE] DebugLayer=%s | StoredValidationMessages=%llu | Exit=0\n", dbg ? "ENABLED" : "UNAVAILABLE", msgs);
    return (msgs == 0) ? 0 : 7;
}
