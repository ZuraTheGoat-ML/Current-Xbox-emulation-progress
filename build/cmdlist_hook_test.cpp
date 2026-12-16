#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall InitFullCmdListVtableProxy(ID3D12GraphicsCommandList*, void*);

int main() {
    void* devProxy = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS((ID3D12Device**)&devProxy));
    ID3D12Device* realDev = *(ID3D12Device**)((uint8_t*)devProxy + 8);

    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC rd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 4096, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* buf = nullptr;
    realDev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buf));

    ID3D12CommandAllocator* alloc = nullptr;
    ID3D12GraphicsCommandList* realCmd = nullptr;
    realDev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    realDev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&realCmd));

    alignas(16) uint8_t cmdProxyBuf[16384] = {};
    HRESULT hrInit = InitFullCmdListVtableProxy(realCmd, cmdProxyBuf);
    ID3D12GraphicsCommandList* cmdProxy = (ID3D12GraphicsCommandList*)cmdProxyBuf;

    // Issue standard C++ COM Vtable Slot 26 call with Xbox-tainted high barrier bits (0x80000000)!
    D3D12_RESOURCE_BARRIER b = {};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition = { buf, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, (D3D12_RESOURCE_STATES)0x80000000, (D3D12_RESOURCE_STATES)(0x80000000 | D3D12_RESOURCE_STATE_COPY_DEST) };
    cmdProxy->ResourceBarrier(1, &b);

    HRESULT hrClose = realCmd->Close();
    printf("[1] InitFullCmdListVtableProxy (96 slots) HR=0x%08lX | Slot 26 Tainted ResourceBarrier -> Close HR=0x%08lX\n", hrInit, hrClose);

    realCmd->Release(); alloc->Release(); buf->Release();
    return 0;
}

