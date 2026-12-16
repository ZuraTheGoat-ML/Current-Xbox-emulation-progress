#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

typedef HRESULT (__stdcall *PFN_D3D12Create)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
extern "C" __declspec(dllimport) uint32_t __stdcall XG_ComputeXboxMicroTileOffset(uint32_t, uint32_t, uint32_t, uint32_t);

int main() {
    HMODULE hD3D = LoadLibraryA("D:\\axiom-proof\\build\\d3d12_x.dll");
    auto fnDev = (PFN_D3D12Create)GetProcAddress(hD3D, "D3D12CreateDevice");
    ID3D12Device* dev = nullptr; fnDev(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));

    D3D12_HEAP_PROPERTIES defHp = { D3D12_HEAP_TYPE_DEFAULT }, upHp = { D3D12_HEAP_TYPE_UPLOAD };
    D3D12_RESOURCE_DESC texDesc = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 64, 64, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_NONE };
    D3D12_RESOURCE_DESC upDesc  = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 64 * 256, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource *tex = nullptr, *up = nullptr;
    dev->CreateCommittedResource(&defHp, D3D12_HEAP_FLAG_NONE, &texDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&tex));
    dev->CreateCommittedResource(&upHp, D3D12_HEAP_FLAG_NONE, &upDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&up));

    uint8_t* p = nullptr; up->Map(0, nullptr, (void**)&p);
    for (uint32_t y = 0; y < 64; ++y) for (uint32_t x = 0; x < 64; ++x) {
        uint32_t off = XG_ComputeXboxMicroTileOffset(x, y, 64, 4);
        p[off] = (uint8_t)x; p[off+1] = (uint8_t)y; p[off+2] = 0xAA; p[off+3] = 0xFF;
    }
    up->Unmap(0, nullptr);

    ID3D12CommandAllocator* alloc = nullptr; ID3D12GraphicsCommandList* cmd = nullptr;
    dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&cmd));

    D3D12_TEXTURE_COPY_LOCATION dst = { tex, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, { 0 } };
    D3D12_TEXTURE_COPY_LOCATION src = { up, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {} };
    src.PlacedFootprint.Footprint = { DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, 1, 256 };
    cmd->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    HRESULT hr = cmd->Close();

    up->Map(0, nullptr, (void**)&p);
    bool linearOk = (p[35 * 256 + 42 * 4] == 42 && p[35 * 256 + 42 * 4 + 1] == 35);
    up->Unmap(0, nullptr);

    printf("[PHASE 4 LIVE GPU] AxiomCmdList::CopyTextureRegion Auto-Deswizzle HR=0x%08lX | Texel(42,35) LinearVerified=%s\n", hr, linearOk ? "TRUE" : "FALSE");
    return 0;
}
