#include <dxgi1_4.h>
#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <string.h>

extern "C" __declspec(dllimport) HRESULT __stdcall XG_DeswizzleTexture2D_RGBA8(const uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t);
extern "C" __declspec(dllimport) HRESULT __stdcall XG_DeswizzleTexture2D_BCn(const uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t, uint32_t);
class AxiomCmdList : public ID3D12GraphicsCommandList {
public:
    ID3D12GraphicsCommandList* r;
    AxiomCmdList(ID3D12GraphicsCommandList* p) : r(p) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown) || IsEqualIID(a, IID_ID3D12Device) || IsEqualIID(a, IID_IDXGIFactory4) || IsEqualIID(a, IID_IDXGIFactory2)) { *b = this; AddRef(); return S_OK; } return r->QueryInterface(a, b); }
    ULONG STDMETHODCALLTYPE AddRef() override { return r->AddRef(); }
    ULONG STDMETHODCALLTYPE Release() override { ULONG x = r->Release(); if (!x) delete this; return x; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return r->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return r->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return r->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR a) override { return r->SetName(a); }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID a, void** b) override { return r->GetDevice(a, b); }
    D3D12_COMMAND_LIST_TYPE STDMETHODCALLTYPE GetType() override { return r->GetType(); }
    HRESULT STDMETHODCALLTYPE Close() override { return r->Close(); }
    HRESULT STDMETHODCALLTYPE Reset(ID3D12CommandAllocator* a, ID3D12PipelineState* b) override { return r->Reset(a, b); }
    void STDMETHODCALLTYPE ClearState(ID3D12PipelineState* a) override { r->ClearState(a); }
    void STDMETHODCALLTYPE DrawInstanced(UINT a, UINT b, UINT c, UINT d) override { r->DrawInstanced(a, b, c, d); }
    void STDMETHODCALLTYPE DrawIndexedInstanced(UINT a, UINT b, UINT c, INT d, UINT e) override { r->DrawIndexedInstanced(a, b, c, d, e); }
    void STDMETHODCALLTYPE Dispatch(UINT a, UINT b, UINT c) override { r->Dispatch(a, b, c); }
    void STDMETHODCALLTYPE CopyBufferRegion(ID3D12Resource* a, UINT64 b, ID3D12Resource* c, UINT64 d, UINT64 e) override { r->CopyBufferRegion(a, b, c, d, e); }
        void STDMETHODCALLTYPE CopyTextureRegion(const D3D12_TEXTURE_COPY_LOCATION* dst, UINT dx, UINT dy, UINT dz, const D3D12_TEXTURE_COPY_LOCATION* src, const D3D12_BOX* box) override {
        if (src && src->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT && src->pResource) {
            DXGI_FORMAT fmt = src->PlacedFootprint.Footprint.Format;
            uint32_t bcBytes = (fmt == DXGI_FORMAT_BC1_UNORM || fmt == DXGI_FORMAT_BC1_UNORM_SRGB || fmt == DXGI_FORMAT_BC4_UNORM) ? 8 :
                               (fmt == DXGI_FORMAT_BC3_UNORM || fmt == DXGI_FORMAT_BC3_UNORM_SRGB || fmt == DXGI_FORMAT_BC5_UNORM || fmt == DXGI_FORMAT_BC7_UNORM || fmt == DXGI_FORMAT_BC7_UNORM_SRGB) ? 16 : 0;
            uint8_t* ptr = nullptr;
            if ((fmt == DXGI_FORMAT_R8G8B8A8_UNORM || bcBytes > 0) && SUCCEEDED(src->pResource->Map(0, nullptr, (void**)&ptr)) && ptr) {
                uint32_t w = src->PlacedFootprint.Footprint.Width, h = src->PlacedFootprint.Footprint.Height, pitch = src->PlacedFootprint.Footprint.RowPitch;
                uint32_t rows = bcBytes ? ((h + 3) / 4) : h;
                uint8_t* tmp = (uint8_t*)malloc((size_t)rows * pitch);
                if (tmp) {
                    memcpy(tmp, ptr + src->PlacedFootprint.Offset, (size_t)rows * pitch);
                    if (bcBytes) XG_DeswizzleTexture2D_BCn(tmp, ptr + src->PlacedFootprint.Offset, w, h, bcBytes, pitch);
                    else XG_DeswizzleTexture2D_RGBA8(tmp, ptr + src->PlacedFootprint.Offset, w, h, pitch);
                    free(tmp);
                }
                src->pResource->Unmap(0, nullptr);
            }
        }
        r->CopyTextureRegion(dst, dx, dy, dz, src, box);
    }
    void STDMETHODCALLTYPE CopyResource(ID3D12Resource* a, ID3D12Resource* b) override { r->CopyResource(a, b); }
    void STDMETHODCALLTYPE CopyTiles(ID3D12Resource* a, const D3D12_TILED_RESOURCE_COORDINATE* b, const D3D12_TILE_REGION_SIZE* c, ID3D12Resource* d, UINT64 e, D3D12_TILE_COPY_FLAGS f) override { r->CopyTiles(a, b, c, d, e, f); }
    void STDMETHODCALLTYPE ResolveSubresource(ID3D12Resource* a, UINT b, ID3D12Resource* c, UINT d, DXGI_FORMAT e) override { r->ResolveSubresource(a, b, c, d, e); }
    void STDMETHODCALLTYPE IASetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY a) override { r->IASetPrimitiveTopology(a); }
    void STDMETHODCALLTYPE RSSetViewports(UINT a, const D3D12_VIEWPORT* b) override { r->RSSetViewports(a, b); }
    void STDMETHODCALLTYPE RSSetScissorRects(UINT a, const D3D12_RECT* b) override { r->RSSetScissorRects(a, b); }
    void STDMETHODCALLTYPE OMSetBlendFactor(const FLOAT a[4]) override { r->OMSetBlendFactor(a); }
    void STDMETHODCALLTYPE OMSetStencilRef(UINT a) override { r->OMSetStencilRef(a); }
    void STDMETHODCALLTYPE SetPipelineState(ID3D12PipelineState* a) override { r->SetPipelineState(a); }
    void STDMETHODCALLTYPE ResourceBarrier(UINT n, const D3D12_RESOURCE_BARRIER* p) override {
        D3D12_RESOURCE_BARRIER c[64] = {}; if (n > 64) n = 64; memcpy(c, p, n * sizeof(D3D12_RESOURCE_BARRIER));
        for (UINT i = 0; i < n; ++i) if (c[i].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION) {
            uint32_t b = 0, a = 0; memcpy(&b, &p[i].Transition.StateBefore, 4); memcpy(&a, &p[i].Transition.StateAfter, 4);
            c[i].Transition.StateBefore = (D3D12_RESOURCE_STATES)(b & 0x3FFFFF); c[i].Transition.StateAfter = (D3D12_RESOURCE_STATES)(a & 0x3FFFFF);
        }
        r->ResourceBarrier(n, c);
    }
    void STDMETHODCALLTYPE ExecuteBundle(ID3D12GraphicsCommandList* a) override { r->ExecuteBundle(a); }
    void STDMETHODCALLTYPE SetDescriptorHeaps(UINT a, ID3D12DescriptorHeap* const* b) override { r->SetDescriptorHeaps(a, b); }
    void STDMETHODCALLTYPE SetComputeRootSignature(ID3D12RootSignature* a) override { r->SetComputeRootSignature(a); }
    void STDMETHODCALLTYPE SetGraphicsRootSignature(ID3D12RootSignature* a) override { r->SetGraphicsRootSignature(a); }
    void STDMETHODCALLTYPE SetComputeRootDescriptorTable(UINT a, D3D12_GPU_DESCRIPTOR_HANDLE b) override { r->SetComputeRootDescriptorTable(a, b); }
    void STDMETHODCALLTYPE SetGraphicsRootDescriptorTable(UINT a, D3D12_GPU_DESCRIPTOR_HANDLE b) override { r->SetGraphicsRootDescriptorTable(a, b); }
    void STDMETHODCALLTYPE SetComputeRoot32BitConstant(UINT a, UINT b, UINT c) override { r->SetComputeRoot32BitConstant(a, b, c); }
    void STDMETHODCALLTYPE SetGraphicsRoot32BitConstant(UINT a, UINT b, UINT c) override { r->SetGraphicsRoot32BitConstant(a, b, c); }
    void STDMETHODCALLTYPE SetComputeRoot32BitConstants(UINT a, UINT b, const void* c, UINT d) override { r->SetComputeRoot32BitConstants(a, b, c, d); }
    void STDMETHODCALLTYPE SetGraphicsRoot32BitConstants(UINT a, UINT b, const void* c, UINT d) override { r->SetGraphicsRoot32BitConstants(a, b, c, d); }
    void STDMETHODCALLTYPE SetComputeRootConstantBufferView(UINT a, D3D12_GPU_VIRTUAL_ADDRESS b) override { r->SetComputeRootConstantBufferView(a, b); }
    void STDMETHODCALLTYPE SetGraphicsRootConstantBufferView(UINT a, D3D12_GPU_VIRTUAL_ADDRESS b) override { r->SetGraphicsRootConstantBufferView(a, b); }
    void STDMETHODCALLTYPE SetComputeRootShaderResourceView(UINT a, D3D12_GPU_VIRTUAL_ADDRESS b) override { r->SetComputeRootShaderResourceView(a, b); }
    void STDMETHODCALLTYPE SetGraphicsRootShaderResourceView(UINT a, D3D12_GPU_VIRTUAL_ADDRESS b) override { r->SetGraphicsRootShaderResourceView(a, b); }
    void STDMETHODCALLTYPE SetComputeRootUnorderedAccessView(UINT a, D3D12_GPU_VIRTUAL_ADDRESS b) override { r->SetComputeRootUnorderedAccessView(a, b); }
    void STDMETHODCALLTYPE SetGraphicsRootUnorderedAccessView(UINT a, D3D12_GPU_VIRTUAL_ADDRESS b) override { r->SetGraphicsRootUnorderedAccessView(a, b); }
    void STDMETHODCALLTYPE IASetIndexBuffer(const D3D12_INDEX_BUFFER_VIEW* a) override { r->IASetIndexBuffer(a); }
    void STDMETHODCALLTYPE IASetVertexBuffers(UINT a, UINT b, const D3D12_VERTEX_BUFFER_VIEW* c) override { r->IASetVertexBuffers(a, b, c); }
    void STDMETHODCALLTYPE SOSetTargets(UINT a, UINT b, const D3D12_STREAM_OUTPUT_BUFFER_VIEW* c) override { r->SOSetTargets(a, b, c); }
    void STDMETHODCALLTYPE OMSetRenderTargets(UINT a, const D3D12_CPU_DESCRIPTOR_HANDLE* b, BOOL c, const D3D12_CPU_DESCRIPTOR_HANDLE* d) override { r->OMSetRenderTargets(a, b, c, d); }
    void STDMETHODCALLTYPE ClearDepthStencilView(D3D12_CPU_DESCRIPTOR_HANDLE a, D3D12_CLEAR_FLAGS b, FLOAT c, UINT8 d, UINT e, const D3D12_RECT* f) override { r->ClearDepthStencilView(a, b, c, d, e, f); }
    void STDMETHODCALLTYPE ClearRenderTargetView(D3D12_CPU_DESCRIPTOR_HANDLE a, const FLOAT b[4], UINT c, const D3D12_RECT* d) override { r->ClearRenderTargetView(a, b, c, d); }
    void STDMETHODCALLTYPE ClearUnorderedAccessViewUint(D3D12_GPU_DESCRIPTOR_HANDLE a, D3D12_CPU_DESCRIPTOR_HANDLE b, ID3D12Resource* c, const UINT d[4], UINT e, const D3D12_RECT* f) override { r->ClearUnorderedAccessViewUint(a, b, c, d, e, f); }
    void STDMETHODCALLTYPE ClearUnorderedAccessViewFloat(D3D12_GPU_DESCRIPTOR_HANDLE a, D3D12_CPU_DESCRIPTOR_HANDLE b, ID3D12Resource* c, const FLOAT d[4], UINT e, const D3D12_RECT* f) override { r->ClearUnorderedAccessViewFloat(a, b, c, d, e, f); }
    void STDMETHODCALLTYPE DiscardResource(ID3D12Resource* a, const D3D12_DISCARD_REGION* b) override { r->DiscardResource(a, b); }
    void STDMETHODCALLTYPE BeginQuery(ID3D12QueryHeap* a, D3D12_QUERY_TYPE b, UINT c) override { r->BeginQuery(a, b, c); }
    void STDMETHODCALLTYPE EndQuery(ID3D12QueryHeap* a, D3D12_QUERY_TYPE b, UINT c) override { r->EndQuery(a, b, c); }
    void STDMETHODCALLTYPE ResolveQueryData(ID3D12QueryHeap* a, D3D12_QUERY_TYPE b, UINT c, UINT d, ID3D12Resource* e, UINT64 f) override { r->ResolveQueryData(a, b, c, d, e, f); }
    void STDMETHODCALLTYPE SetPredication(ID3D12Resource* a, UINT64 b, D3D12_PREDICATION_OP c) override { r->SetPredication(a, b, c); }
    void STDMETHODCALLTYPE SetMarker(UINT a, const void* b, UINT c) override { r->SetMarker(a, b, c); }
    void STDMETHODCALLTYPE BeginEvent(UINT a, const void* b, UINT c) override { r->BeginEvent(a, b, c); }
    void STDMETHODCALLTYPE EndEvent() override { r->EndEvent(); }
    void STDMETHODCALLTYPE ExecuteIndirect(ID3D12CommandSignature* a, UINT b, ID3D12Resource* c, UINT64 d, ID3D12Resource* e, UINT64 f) override { r->ExecuteIndirect(a, b, c, d, e, f); }
};


#include <wincrypt.h>
static void RecomputeDxbcHash(uint8_t* dxbc, size_t totalSize) {
    if (!dxbc || totalSize < 32) return;
    HCRYPTPROV hProv = 0; HCRYPTHASH hHash = 0;
    if (!CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) return;
    if (CryptCreateHash(hProv, CALG_MD5, 0, 0, &hHash)) {
        const uint8_t* payload = dxbc + 20;
        uint32_t payloadLen = (uint32_t)(totalSize - 20);
        uint32_t fullBlocks = payloadLen & ~63U;
        if (fullBlocks) CryptHashData(hHash, payload, fullBlocks, 0);
        uint8_t tail[128] = {};
        uint32_t rem = payloadLen - fullBlocks;
        if (rem) memcpy(tail, payload + fullBlocks, rem);
        tail[rem] = 0x80;
        uint32_t padBlockLen = (rem >= 56) ? 128 : 64;
        uint32_t bitLen = payloadLen * 8;
        uint32_t dwords = (payloadLen * 2) | 1;
        memcpy(tail + padBlockLen - 8, &bitLen, 4);
        memcpy(tail + padBlockLen - 4, &dwords, 4);
        CryptHashData(hHash, tail, padBlockLen, 0);
        DWORD hashLen = 16;
        CryptGetHashParam(hHash, HP_HASHVAL, dxbc + 4, &hashLen, 0);
        CryptDestroyHash(hHash);
    }
    CryptReleaseContext(hProv, 0);
}
#include <d3dcompiler.h>
static void* SanitizeXboxShaderOfficial(const void* src, size_t sz, size_t* outSz) {
    if (!src || sz < 36) return nullptr;
    typedef HRESULT (WINAPI *PFN_Strip)(LPCVOID, SIZE_T, UINT, ID3DBlob**);
    static PFN_Strip fnStrip = (PFN_Strip)GetProcAddress(LoadLibraryA("d3dcompiler_47.dll"), "D3DStripShader");
    if (!fnStrip) return nullptr;
    ID3DBlob* stripped = nullptr;
    if (SUCCEEDED(fnStrip(src, sz, 0x10 /* D3DCOMPILER_STRIP_ROOT_SIGNATURE */, &stripped)) && stripped) {
        size_t nsz = stripped->GetBufferSize();
        void* dst = malloc(nsz);
        if (dst) { memcpy(dst, stripped->GetBufferPointer(), nsz); *outSz = nsz; }
        stripped->Release();
        return dst;
    }
    return nullptr;
}
static void* SanitizeXboxShaderLegacy(const void* src, size_t sz, size_t* outSz) {
    if (!src || sz < 36) return nullptr;
    uint32_t magic = 0, chunks = 0; memcpy(&magic, src, 4); memcpy(&chunks, (const uint8_t*)src + 28, 4);
    if (magic != 0x43425844 || chunks == 0 || chunks > 32) return nullptr;
    const uint32_t* offs = (const uint32_t*)((const uint8_t*)src + 32);
    uint32_t keep[32] = {}, kCnt = 0; size_t pay = 0;
    for (uint32_t i = 0; i < chunks; ++i) {
        uint32_t o = offs[i], tag = 0, cs = 0;
        if (o + 8 > sz) return nullptr;
        memcpy(&tag, (const uint8_t*)src + o, 4); memcpy(&cs, (const uint8_t*)src + o + 4, 4);
        if (tag == 0x30535452) continue; // Strip embedded Xbox 'RTS0'
        keep[kCnt++] = i; pay += 8 + cs;
    }
    size_t hdr = 32 + kCnt * 4, tot = hdr + pay;
    uint8_t* dst = (uint8_t*)malloc(tot); if (!dst) return nullptr;
    memcpy(dst, src, 32); uint32_t t32 = (uint32_t)tot; memcpy(dst + 24, &t32, 4); memcpy(dst + 28, &kCnt, 4);
    uint32_t* noffs = (uint32_t*)(dst + 32); uint32_t cur = (uint32_t)hdr;
    for (uint32_t k = 0; k < kCnt; ++k) {
        uint32_t oo = offs[keep[k]], tag = 0, cs = 0;
        memcpy(&tag, (const uint8_t*)src + oo, 4); memcpy(&cs, (const uint8_t*)src + oo + 4, 4);
        noffs[k] = cur; memcpy(dst + cur, (const uint8_t*)src + oo, 8 + cs);
        if (tag == 0x30494653 && cs >= 4) { uint32_t sf = 0; memcpy(&sf, dst + cur + 8, 4); sf &= 0xFFFFF; memcpy(dst + cur + 8, &sf, 4); }
        cur += 8 + cs;
    }
    RecomputeDxbcHash(dst, tot); *outSz = tot; return dst;
}

class AxiomCommandQueue : public ID3D12CommandQueue {
public:
    ID3D12CommandQueue* r;
    AxiomCommandQueue(ID3D12CommandQueue* p) : r(p) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown) || IsEqualIID(a, IID_ID3D12Device) || IsEqualIID(a, IID_IDXGIFactory4) || IsEqualIID(a, IID_IDXGIFactory2)) { *b = this; AddRef(); return S_OK; } return r->QueryInterface(a, b); }
    ULONG STDMETHODCALLTYPE AddRef() override { return r->AddRef(); }
    ULONG STDMETHODCALLTYPE Release() override { ULONG x = r->Release(); if (!x) delete this; return x; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return r->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return r->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return r->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR a) override { return r->SetName(a); }
    HRESULT STDMETHODCALLTYPE GetDevice(REFIID a, void** b) override { return r->GetDevice(a, b); }
    void STDMETHODCALLTYPE UpdateTileMappings(ID3D12Resource* a, UINT b, const D3D12_TILED_RESOURCE_COORDINATE* c, const D3D12_TILE_REGION_SIZE* d, ID3D12Heap* e, UINT f, const D3D12_TILE_RANGE_FLAGS* g, const UINT* h, const UINT* i, D3D12_TILE_MAPPING_FLAGS j) override { r->UpdateTileMappings(a, b, c, d, e, f, g, h, i, j); }
    void STDMETHODCALLTYPE CopyTileMappings(ID3D12Resource* a, const D3D12_TILED_RESOURCE_COORDINATE* b, ID3D12Resource* c, const D3D12_TILED_RESOURCE_COORDINATE* d, const D3D12_TILE_REGION_SIZE* e, D3D12_TILE_MAPPING_FLAGS f) override { r->CopyTileMappings(a, b, c, d, e, f); }
    void STDMETHODCALLTYPE ExecuteCommandLists(UINT n, ID3D12CommandList* const* lists) override {
        ID3D12CommandList* unwrapped[64] = {};
        if (n > 64) n = 64;
        for (UINT i = 0; i < n; ++i) {
            AxiomCmdList* ac = (AxiomCmdList*)lists[i];
            unwrapped[i] = ac ? ac->r : nullptr;
        }
        r->ExecuteCommandLists(n, unwrapped);
    }
    void STDMETHODCALLTYPE SetMarker(UINT a, const void* b, UINT c) override { r->SetMarker(a, b, c); }
    void STDMETHODCALLTYPE BeginEvent(UINT a, const void* b, UINT c) override { r->BeginEvent(a, b, c); }
    void STDMETHODCALLTYPE EndEvent() override { r->EndEvent(); }
    HRESULT STDMETHODCALLTYPE Signal(ID3D12Fence* a, UINT64 b) override { return r->Signal(a, b); }
    HRESULT STDMETHODCALLTYPE Wait(ID3D12Fence* a, UINT64 b) override { return r->Wait(a, b); }
    HRESULT STDMETHODCALLTYPE GetTimestampFrequency(UINT64* a) override { return r->GetTimestampFrequency(a); }
    HRESULT STDMETHODCALLTYPE GetClockCalibration(UINT64* a, UINT64* b) override { return r->GetClockCalibration(a, b); }
    D3D12_COMMAND_QUEUE_DESC* STDMETHODCALLTYPE GetDesc(D3D12_COMMAND_QUEUE_DESC* out) override { return r->GetDesc(out); }
};
class AxiomDevice : public ID3D12Device {
public:
    ID3D12Device* r;
    AxiomDevice(ID3D12Device* p) : r(p) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown) || IsEqualIID(a, IID_ID3D12Device) || IsEqualIID(a, IID_IDXGIFactory4) || IsEqualIID(a, IID_IDXGIFactory2)) { *b = this; AddRef(); return S_OK; } return r->QueryInterface(a, b); }
    ULONG STDMETHODCALLTYPE AddRef() override { return r->AddRef(); }
    ULONG STDMETHODCALLTYPE Release() override { ULONG x = r->Release(); if (!x) delete this; return x; }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return r->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return r->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return r->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE SetName(LPCWSTR a) override { return r->SetName(a); }
    UINT STDMETHODCALLTYPE GetNodeCount() override { return r->GetNodeCount(); }
    HRESULT STDMETHODCALLTYPE CreateCommandQueue(const D3D12_COMMAND_QUEUE_DESC* a, REFIID b, void** c) override { ID3D12CommandQueue* rq = nullptr; HRESULT hr = r->CreateCommandQueue(a, b, (void**)&rq); if (SUCCEEDED(hr) && rq) *c = new AxiomCommandQueue(rq); return hr; }
    HRESULT STDMETHODCALLTYPE CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE a, REFIID b, void** c) override { return r->CreateCommandAllocator(a, b, c); }
        HRESULT STDMETHODCALLTYPE CreateGraphicsPipelineState(const D3D12_GRAPHICS_PIPELINE_STATE_DESC* d, REFIID b, void** c) override {
        D3D12_GRAPHICS_PIPELINE_STATE_DESC clean = {}; memcpy(&clean, d, sizeof(clean));
        uint32_t pf = 0; memcpy(&pf, &d->Flags, 4); clean.Flags = (D3D12_PIPELINE_STATE_FLAGS)(pf & 0x3);
        size_t vsz = 0, psz = 0;
        void* cvs = SanitizeXboxShaderOfficial(clean.VS.pShaderBytecode, clean.VS.BytecodeLength, &vsz);
        void* cps = SanitizeXboxShaderOfficial(clean.PS.pShaderBytecode, clean.PS.BytecodeLength, &psz);
        if (cvs) { clean.VS.pShaderBytecode = cvs; clean.VS.BytecodeLength = vsz; }
        if (cps) { clean.PS.pShaderBytecode = cps; clean.PS.BytecodeLength = psz; }
        HRESULT hr = r->CreateGraphicsPipelineState(&clean, b, c);
        if (cvs) free(cvs); if (cps) free(cps); return hr;
    }
    HRESULT STDMETHODCALLTYPE CreateComputePipelineState(const D3D12_COMPUTE_PIPELINE_STATE_DESC* a, REFIID b, void** c) override { return r->CreateComputePipelineState(a, b, c); }
    HRESULT STDMETHODCALLTYPE CreateCommandList(UINT m, D3D12_COMMAND_LIST_TYPE t, ID3D12CommandAllocator* a, ID3D12PipelineState* p, REFIID riid, void** ppv) override {
        ID3D12GraphicsCommandList* rc = nullptr; HRESULT hr = r->CreateCommandList(m, t, a, p, riid, (void**)&rc);
        if (SUCCEEDED(hr) && rc) *ppv = new AxiomCmdList(rc); return hr;
    }
    HRESULT STDMETHODCALLTYPE CheckFeatureSupport(D3D12_FEATURE a, void* b, UINT c) override { return r->CheckFeatureSupport(a, b, c); }
        HRESULT STDMETHODCALLTYPE CreateDescriptorHeap(const D3D12_DESCRIPTOR_HEAP_DESC* a, REFIID b, void** c) override {
        D3D12_DESCRIPTOR_HEAP_DESC clean = *a; uint32_t f = 0; memcpy(&f, &a->Flags, 4);
        clean.Flags = (D3D12_DESCRIPTOR_HEAP_FLAGS)(f & 0x1); return r->CreateDescriptorHeap(&clean, b, c);
    }
    UINT STDMETHODCALLTYPE GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE a) override { return r->GetDescriptorHandleIncrementSize(a); }
    HRESULT STDMETHODCALLTYPE CreateRootSignature(UINT a, const void* b, SIZE_T c, REFIID d, void** e) override { return r->CreateRootSignature(a, b, c, d, e); }
    void STDMETHODCALLTYPE CreateConstantBufferView(const D3D12_CONSTANT_BUFFER_VIEW_DESC* a, D3D12_CPU_DESCRIPTOR_HANDLE b) override { r->CreateConstantBufferView(a, b); }
    void STDMETHODCALLTYPE CreateShaderResourceView(ID3D12Resource* a, const D3D12_SHADER_RESOURCE_VIEW_DESC* b, D3D12_CPU_DESCRIPTOR_HANDLE c) override { r->CreateShaderResourceView(a, b, c); }
    void STDMETHODCALLTYPE CreateUnorderedAccessView(ID3D12Resource* a, ID3D12Resource* b, const D3D12_UNORDERED_ACCESS_VIEW_DESC* c, D3D12_CPU_DESCRIPTOR_HANDLE d) override { r->CreateUnorderedAccessView(a, b, c, d); }
    void STDMETHODCALLTYPE CreateRenderTargetView(ID3D12Resource* a, const D3D12_RENDER_TARGET_VIEW_DESC* b, D3D12_CPU_DESCRIPTOR_HANDLE c) override { r->CreateRenderTargetView(a, b, c); }
    void STDMETHODCALLTYPE CreateDepthStencilView(ID3D12Resource* a, const D3D12_DEPTH_STENCIL_VIEW_DESC* b, D3D12_CPU_DESCRIPTOR_HANDLE c) override { r->CreateDepthStencilView(a, b, c); }
    void STDMETHODCALLTYPE CreateSampler(const D3D12_SAMPLER_DESC* a, D3D12_CPU_DESCRIPTOR_HANDLE b) override { r->CreateSampler(a, b); }
    void STDMETHODCALLTYPE CopyDescriptors(UINT a, const D3D12_CPU_DESCRIPTOR_HANDLE* b, const UINT* c, UINT d, const D3D12_CPU_DESCRIPTOR_HANDLE* e, const UINT* f, D3D12_DESCRIPTOR_HEAP_TYPE g) override { r->CopyDescriptors(a, b, c, d, e, f, g); }
    void STDMETHODCALLTYPE CopyDescriptorsSimple(UINT a, D3D12_CPU_DESCRIPTOR_HANDLE b, D3D12_CPU_DESCRIPTOR_HANDLE c, D3D12_DESCRIPTOR_HEAP_TYPE d) override { r->CopyDescriptorsSimple(a, b, c, d); }
    D3D12_RESOURCE_ALLOCATION_INFO* STDMETHODCALLTYPE GetResourceAllocationInfo(D3D12_RESOURCE_ALLOCATION_INFO* out, UINT a, UINT b, const D3D12_RESOURCE_DESC* c) override { return r->GetResourceAllocationInfo(out, a, b, c); }
    D3D12_HEAP_PROPERTIES* STDMETHODCALLTYPE GetCustomHeapProperties(D3D12_HEAP_PROPERTIES* out, UINT a, D3D12_HEAP_TYPE b) override { return r->GetCustomHeapProperties(out, a, b); }
    HRESULT STDMETHODCALLTYPE CreateCommittedResource(const D3D12_HEAP_PROPERTIES* hp, D3D12_HEAP_FLAGS hf, const D3D12_RESOURCE_DESC* rd, D3D12_RESOURCE_STATES st, const D3D12_CLEAR_VALUE* cv, REFIID riid, void** ppv) override {
        D3D12_RESOURCE_DESC c = {}; memcpy(&c, rd, sizeof(c)); uint32_t f = 0, h = 0; memcpy(&f, &rd->Flags, 4); memcpy(&h, &hf, 4);
        c.Flags = (D3D12_RESOURCE_FLAGS)(f & 0x3F); c.Layout = (c.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) ? D3D12_TEXTURE_LAYOUT_ROW_MAJOR : D3D12_TEXTURE_LAYOUT_UNKNOWN;
        return r->CreateCommittedResource(hp, (D3D12_HEAP_FLAGS)(h & 0xFF), &c, st, cv, riid, ppv);
    }
    HRESULT STDMETHODCALLTYPE CreateHeap(const D3D12_HEAP_DESC* hd, REFIID riid, void** ppv) override {
        D3D12_HEAP_DESC c = *hd; uint32_t f = 0; memcpy(&f, &hd->Flags, 4); c.Flags = (D3D12_HEAP_FLAGS)(f & 0xFF); return r->CreateHeap(&c, riid, ppv);
    }
    HRESULT STDMETHODCALLTYPE CreatePlacedResource(ID3D12Heap* h, UINT64 o, const D3D12_RESOURCE_DESC* rd, D3D12_RESOURCE_STATES st, const D3D12_CLEAR_VALUE* cv, REFIID riid, void** ppv) override {
        D3D12_RESOURCE_DESC c = {}; memcpy(&c, rd, sizeof(c)); uint32_t f = 0, s = 0; memcpy(&f, &rd->Flags, 4); memcpy(&s, &st, 4);
        c.Flags = (D3D12_RESOURCE_FLAGS)(f & 0x3F); c.Layout = (c.Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) ? D3D12_TEXTURE_LAYOUT_ROW_MAJOR : D3D12_TEXTURE_LAYOUT_UNKNOWN;
        return r->CreatePlacedResource(h, o, &c, (D3D12_RESOURCE_STATES)(s & 0x3FFFFF), cv, riid, ppv);
    }
    HRESULT STDMETHODCALLTYPE CreateReservedResource(const D3D12_RESOURCE_DESC* a, D3D12_RESOURCE_STATES b, const D3D12_CLEAR_VALUE* c, REFIID d, void** e) override { return r->CreateReservedResource(a, b, c, d, e); }
    HRESULT STDMETHODCALLTYPE CreateSharedHandle(ID3D12DeviceChild* a, const SECURITY_ATTRIBUTES* b, DWORD c, LPCWSTR d, HANDLE* e) override { return r->CreateSharedHandle(a, b, c, d, e); }
    HRESULT STDMETHODCALLTYPE OpenSharedHandle(HANDLE a, REFIID b, void** c) override { return r->OpenSharedHandle(a, b, c); }
    HRESULT STDMETHODCALLTYPE OpenSharedHandleByName(LPCWSTR a, DWORD b, HANDLE* c) override { return r->OpenSharedHandleByName(a, b, c); }
    HRESULT STDMETHODCALLTYPE MakeResident(UINT a, ID3D12Pageable* const* b) override { return r->MakeResident(a, b); }
    HRESULT STDMETHODCALLTYPE Evict(UINT a, ID3D12Pageable* const* b) override { return r->Evict(a, b); }
    HRESULT STDMETHODCALLTYPE CreateFence(UINT64 a, D3D12_FENCE_FLAGS b, REFIID c, void** d) override { return r->CreateFence(a, b, c, d); }
    HRESULT STDMETHODCALLTYPE GetDeviceRemovedReason() override { return r->GetDeviceRemovedReason(); }
    void STDMETHODCALLTYPE GetCopyableFootprints(const D3D12_RESOURCE_DESC* a, UINT b, UINT c, UINT64 d, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* e, UINT* f, UINT64* g, UINT64* h) override { r->GetCopyableFootprints(a, b, c, d, e, f, g, h); }
    HRESULT STDMETHODCALLTYPE CreateQueryHeap(const D3D12_QUERY_HEAP_DESC* a, REFIID b, void** c) override { return r->CreateQueryHeap(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetStablePowerState(BOOL a) override { return r->SetStablePowerState(a); }
    HRESULT STDMETHODCALLTYPE CreateCommandSignature(const D3D12_COMMAND_SIGNATURE_DESC* a, ID3D12RootSignature* b, REFIID c, void** d) override { return r->CreateCommandSignature(a, b, c, d); }
    void STDMETHODCALLTYPE GetResourceTiling(ID3D12Resource* a, UINT* b, D3D12_PACKED_MIP_INFO* c, D3D12_TILE_SHAPE* d, UINT* e, UINT f, D3D12_SUBRESOURCE_TILING* g) override { r->GetResourceTiling(a, b, c, d, e, f, g); }
    LUID* STDMETHODCALLTYPE GetAdapterLuid(LUID* out) override { return r->GetAdapterLuid(out); }
};

extern "C" __declspec(dllexport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t lvl, REFIID riid, void** ppv) {
    if (!ppv) return E_INVALIDARG;
    ID3D12Device* realDev = nullptr;
    HRESULT hr = D3D12CreateDevice(nullptr, (D3D_FEATURE_LEVEL)lvl, riid, (void**)&realDev);
    if (SUCCEEDED(hr) && realDev) *ppv = new AxiomDevice(realDev);
    return hr;
}





class AxiomDXGIAdapter : public IDXGIAdapter1 {
public:
    IDXGIAdapter1* r;
    AxiomDXGIAdapter(IDXGIAdapter1* p) : r(p) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown) || IsEqualIID(a, IID_ID3D12Device) || IsEqualIID(a, IID_IDXGIFactory4) || IsEqualIID(a, IID_IDXGIFactory2)) { *b = this; AddRef(); return S_OK; } return r->QueryInterface(a, b); }
    ULONG STDMETHODCALLTYPE AddRef() override { return r->AddRef(); }
    ULONG STDMETHODCALLTYPE Release() override { ULONG x = r->Release(); if (!x) delete this; return x; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return r->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return r->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return r->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID a, void** b) override { return r->GetParent(a, b); }
    HRESULT STDMETHODCALLTYPE EnumOutputs(UINT a, IDXGIOutput** b) override { return r->EnumOutputs(a, b); }
    HRESULT STDMETHODCALLTYPE GetDesc(DXGI_ADAPTER_DESC* d) override {
        HRESULT hr = r->GetDesc(d);
        if (SUCCEEDED(hr) && d) { wcscpy_s(d->Description, L"Xbox Series X GPU (AXIOM-Anaconda)"); d->DedicatedVideoMemory = 13958643712ULL; }
        return hr;
    }
    HRESULT STDMETHODCALLTYPE CheckInterfaceSupport(REFGUID a, LARGE_INTEGER* b) override { return r->CheckInterfaceSupport(a, b); }
    HRESULT STDMETHODCALLTYPE GetDesc1(DXGI_ADAPTER_DESC1* d) override {
        HRESULT hr = r->GetDesc1(d);
        if (SUCCEEDED(hr) && d) { wcscpy_s(d->Description, L"Xbox Series X GPU (AXIOM-Anaconda)"); d->DedicatedVideoMemory = 13958643712ULL; }
        return hr;
    }
};
class AxiomDXGIFactory : public IDXGIFactory4 {
public:
    IDXGIFactory4* r;
    AxiomDXGIFactory(IDXGIFactory4* p) : r(p) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown) || IsEqualIID(a, IID_ID3D12Device) || IsEqualIID(a, IID_IDXGIFactory4) || IsEqualIID(a, IID_IDXGIFactory2)) { *b = this; AddRef(); return S_OK; } return r->QueryInterface(a, b); }
    ULONG STDMETHODCALLTYPE AddRef() override { return r->AddRef(); }
    ULONG STDMETHODCALLTYPE Release() override { ULONG x = r->Release(); if (!x) delete this; return x; }
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID a, UINT b, const void* c) override { return r->SetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID a, const IUnknown* b) override { return r->SetPrivateDataInterface(a, b); }
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID a, UINT* b, void* c) override { return r->GetPrivateData(a, b, c); }
    HRESULT STDMETHODCALLTYPE GetParent(REFIID a, void** b) override { return r->GetParent(a, b); }
    HRESULT STDMETHODCALLTYPE EnumAdapters(UINT a, IDXGIAdapter** b) override { return r->EnumAdapters(a, b); }
    HRESULT STDMETHODCALLTYPE MakeWindowAssociation(HWND a, UINT b) override { return r->MakeWindowAssociation(a, b); }
    HRESULT STDMETHODCALLTYPE GetWindowAssociation(HWND* a) override { return r->GetWindowAssociation(a); }
    HRESULT STDMETHODCALLTYPE CreateSwapChain(IUnknown* dev, DXGI_SWAP_CHAIN_DESC* d, IDXGISwapChain** sc) override {
        AxiomCommandQueue* aq = (AxiomCommandQueue*)dev;
        return r->CreateSwapChain(aq ? (IUnknown*)aq->r : dev, d, sc);
    }
    HRESULT STDMETHODCALLTYPE CreateSoftwareAdapter(HMODULE a, IDXGIAdapter** b) override { return r->CreateSoftwareAdapter(a, b); }
    HRESULT STDMETHODCALLTYPE EnumAdapters1(UINT a, IDXGIAdapter1** b) override { IDXGIAdapter1* ra = nullptr; HRESULT hr = r->EnumAdapters1(a, &ra); if (SUCCEEDED(hr) && ra) *b = new AxiomDXGIAdapter(ra); return hr; }
    BOOL STDMETHODCALLTYPE IsCurrent() override { return r->IsCurrent(); }
    BOOL STDMETHODCALLTYPE IsWindowedStereoEnabled() override { return r->IsWindowedStereoEnabled(); }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForHwnd(IUnknown* dev, HWND h, const DXGI_SWAP_CHAIN_DESC1* d, const DXGI_SWAP_CHAIN_FULLSCREEN_DESC* fd, IDXGIOutput* o, IDXGISwapChain1** sc) override {
        AxiomCommandQueue* aq = (AxiomCommandQueue*)dev;
        return r->CreateSwapChainForHwnd(aq ? (IUnknown*)aq->r : dev, h, d, fd, o, sc);
    }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForCoreWindow(IUnknown* dev, IUnknown* w, const DXGI_SWAP_CHAIN_DESC1* d, IDXGIOutput* o, IDXGISwapChain1** sc) override {
        AxiomCommandQueue* aq = (AxiomCommandQueue*)dev;
        return r->CreateSwapChainForCoreWindow(aq ? (IUnknown*)aq->r : dev, w, d, o, sc);
    }
    HRESULT STDMETHODCALLTYPE GetSharedResourceAdapterLuid(HANDLE a, LUID* b) override { return r->GetSharedResourceAdapterLuid(a, b); }
    HRESULT STDMETHODCALLTYPE RegisterStereoStatusWindow(HWND a, UINT b, DWORD* c) override { return r->RegisterStereoStatusWindow(a, b, c); }
    HRESULT STDMETHODCALLTYPE RegisterStereoStatusEvent(HANDLE a, DWORD* b) override { return r->RegisterStereoStatusEvent(a, b); }
    void STDMETHODCALLTYPE UnregisterStereoStatus(DWORD a) override { r->UnregisterStereoStatus(a); }
    HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusWindow(HWND a, UINT b, DWORD* c) override { return r->RegisterOcclusionStatusWindow(a, b, c); }
    HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusEvent(HANDLE a, DWORD* b) override { return r->RegisterOcclusionStatusEvent(a, b); }
    void STDMETHODCALLTYPE UnregisterOcclusionStatus(DWORD a) override { r->UnregisterOcclusionStatus(a); }
    HRESULT STDMETHODCALLTYPE CreateSwapChainForComposition(IUnknown* dev, const DXGI_SWAP_CHAIN_DESC1* d, IDXGIOutput* o, IDXGISwapChain1** sc) override {
        AxiomCommandQueue* aq = (AxiomCommandQueue*)dev;
        return r->CreateSwapChainForComposition(aq ? (IUnknown*)aq->r : dev, d, o, sc);
    }
    UINT STDMETHODCALLTYPE GetCreationFlags() override { return r->GetCreationFlags(); }
    HRESULT STDMETHODCALLTYPE EnumAdapterByLuid(LUID a, REFIID b, void** c) override { return r->EnumAdapterByLuid(a, b, c); }
    HRESULT STDMETHODCALLTYPE EnumWarpAdapter(REFIID a, void** b) override { return r->EnumWarpAdapter(a, b); }
};
extern "C" HRESULT __stdcall D3D12CreateDevice(IUnknown* pAdapter, D3D_FEATURE_LEVEL minLvl, REFIID riid, void** ppDevice) {
    if (!ppDevice) return E_INVALIDARG;
    typedef HRESULT (__stdcall *PFN_SysD3D12)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
    char sys[MAX_PATH]; GetSystemDirectoryA(sys, MAX_PATH); strcat_s(sys, "\\d3d12.dll");
    HMODULE hSys = LoadLibraryA(sys);
    auto fn = hSys ? (PFN_SysD3D12)GetProcAddress(hSys, "D3D12CreateDevice") : nullptr;
    if (!fn) return E_FAIL;
    ID3D12Device* realDev = nullptr;
    HRESULT hr = fn(pAdapter, minLvl, riid, (void**)&realDev);
    if (SUCCEEDED(hr) && realDev) *ppDevice = new AxiomDevice(realDev);
    return hr;
}
extern "C" HRESULT __stdcall CreateDXGIFactory2(UINT flags, REFIID riid, void** ppFactory) {
    typedef HRESULT (__stdcall *PFN_SysDXGI2)(UINT, REFIID, void**);
    char sys[MAX_PATH]; GetSystemDirectoryA(sys, MAX_PATH); strcat_s(sys, "\\dxgi.dll");
    HMODULE hSys = LoadLibraryA(sys);
    auto fn = hSys ? (PFN_SysDXGI2)GetProcAddress(hSys, "CreateDXGIFactory2") : nullptr;
    IDXGIFactory4* rf = nullptr; HRESULT hr = fn ? fn(flags, riid, (void**)&rf) : E_FAIL; if (SUCCEEDED(hr) && rf) *ppFactory = new AxiomDXGIFactory(rf); return hr;
}










