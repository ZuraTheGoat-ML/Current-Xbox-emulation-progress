#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>

int main() {
    IDXGIFactory4* fac = nullptr; CreateDXGIFactory2(0, IID_PPV_ARGS(&fac));
    IDXGIAdapter1* ad = nullptr; fac->EnumAdapters1(0, &ad);
    DXGI_ADAPTER_DESC1 desc = {}; ad->GetDesc1(&desc);

    ID3D12Device* dev = nullptr; D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    D3D12_FEATURE_DATA_ARCHITECTURE arch = {};
    dev->CheckFeatureSupport(D3D12_FEATURE_ARCHITECTURE, &arch, sizeof(arch));

    printf("[PHASE 5 GPU SPOOF] Adapter=\"%ls\" | DedicatedVRAM=%.1f GB | UnifiedMemory(UMA)=%d | CacheCoherentUMA=%d\n",
           desc.Description, desc.DedicatedVideoMemory / (1024.0 * 1024.0 * 1024.0), arch.UMA, arch.CacheCoherentUMA);
    return 0;
}
