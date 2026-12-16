#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreateCommittedResourceX(void*, const D3D12_HEAP_PROPERTIES*, D3D12_HEAP_FLAGS, const D3D12_RESOURCE_DESC*, D3D12_RESOURCE_STATES, const D3D12_CLEAR_VALUE*, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreateDescriptorHeapX(void*, const D3D12_DESCRIPTOR_HEAP_DESC*, REFIID, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreateShaderResourceViewX(void*, ID3D12Resource*, const D3D12_SHADER_RESOURCE_VIEW_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);
extern "C" __declspec(dllimport) HRESULT __stdcall D3D12X_CreateSamplerX(void*, const D3D12_SAMPLER_DESC*, D3D12_CPU_DESCRIPTOR_HANDLE);

int main() {
    void* devProxy = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS((ID3D12Device**)&devProxy));

    // 1. Create Shader-Visible CBV_SRV_UAV Heap (1024 descriptors) with Xbox-tainted high flag bits
    D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 1024, (D3D12_DESCRIPTOR_HEAP_FLAGS)0x80000001, 0 };
    ID3D12DescriptorHeap* srvHeap = nullptr;
    HRESULT hr1 = D3D12X_CreateDescriptorHeapX(devProxy, &srvHeapDesc, IID_PPV_ARGS(&srvHeap));

    // 2. Create Shader-Visible Sampler Heap (64 samplers)
    D3D12_DESCRIPTOR_HEAP_DESC sampHeapDesc = { D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 64, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12DescriptorHeap* sampHeap = nullptr;
    HRESULT hr2 = D3D12X_CreateDescriptorHeapX(devProxy, &sampHeapDesc, IID_PPV_ARGS(&sampHeap));

    // 3. Allocate 512x512 RGBA8 Texture2D & bind ShaderResourceView + Anisotropic Sampler on live GPU!
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC texDesc = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 512, 512, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* tex = nullptr;
    D3D12X_CreateCommittedResourceX(devProxy, &hp, D3D12_HEAP_FLAG_NONE, &texDesc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, nullptr, IID_PPV_ARGS(&tex));

    HRESULT hr3 = D3D12X_CreateShaderResourceViewX(devProxy, tex, nullptr, srvHeap->GetCPUDescriptorHandleForHeapStart());

    D3D12_SAMPLER_DESC sd = {};
    sd.Filter = D3D12_FILTER_ANISOTROPIC;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sd.MaxAnisotropy = 16;
    sd.MaxLOD = D3D12_FLOAT32_MAX;
    HRESULT hr4 = D3D12X_CreateSamplerX(devProxy, &sd, sampHeap->GetCPUDescriptorHandleForHeapStart());

    printf("[1] CBV_SRV_UAV Heap (1024 slots) HR=0x%08lX | Ptr=%p\n", hr1, srvHeap);
    printf("[2] Sampler Heap (64 slots) HR=0x%08lX | Ptr=%p\n", hr2, sampHeap);
    printf("[3] Texture2D SRV Bind HR=0x%08lX | Anisotropic Sampler Bind HR=0x%08lX\n", hr3, hr4);

    if (tex) tex->Release();
    if (sampHeap) sampHeap->Release();
    if (srvHeap) srvHeap->Release();
    return 0;
}
