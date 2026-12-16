#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>

int main() {
    ID3D12Device* dev = nullptr;
    HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    // Prove IAT was hijacked: dev->CreateHeap with Xbox-tainted flag 0x80000000 ONLY succeeds if dev is AxiomDevice!
    D3D12_HEAP_DESC hd = { 65536, { D3D12_HEAP_TYPE_DEFAULT }, 0, (D3D12_HEAP_FLAGS)(0x80000000 | D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS) };
    ID3D12Heap* heap = nullptr;
    HRESULT hrHeap = dev->CreateHeap(&hd, IID_PPV_ARGS(&heap));
    printf("[vanilla_dx12_app.exe] Standard D3D12CreateDevice HR=0x%08lX | Tainted CreateHeap (Intercepted via IAT!) HR=0x%08lX | Heap=%p\n",
           hr, hrHeap, heap);
    return 0;
}
