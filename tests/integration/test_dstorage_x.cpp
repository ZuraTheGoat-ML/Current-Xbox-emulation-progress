#include "XGameRuntimeInit.h"
#include "d3d12_xs.h"
#include "dstorage_x.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    if (DStorageGetFactory(IID_IUnknown, nullptr) != E_INVALIDARG) return 1;
    if (FAILED(XGameRuntimeInitialize())) return 2;

    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&dev))) || !dev) return 3;

    // 1. Write a 2-segment AAA asset archive: [0..15] raw magic header, [16..21] RLE pairs (10x0xAA, 12x0x55, 10x0xCC -> 32B)
    const wchar_t* pakPath = L"D:\\axiom-proof\\out\\dstorage_test.pak";
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, pakPath, L"wb") != 0 || !fp) return 4;
    const char hdr[16] = "AXIOM_PAK_V1___";
    const uint8_t rle[6] = { 10, 0xAA, 12, 0x55, 10, 0xCC };
    fwrite(hdr, 1, 16, fp); fwrite(rle, 1, 6, fp); fclose(fp);

    IDStorageFactoryX* fac = nullptr;
    if (FAILED(DStorageGetFactory(IID_IUnknown, (void**)&fac)) || !fac) return 5;
    IDStorageFileX* file = nullptr;
    if (FAILED(fac->OpenFile(pakPath, IID_IUnknown, (void**)&file)) || !file) return 6;

    DSTORAGE_QUEUE_DESC qd = { DSTORAGE_REQUEST_SOURCE_FILE, 32, 0, "AaaStreamQ", dev };
    IDStorageQueueX* dq = nullptr;
    if (FAILED(fac->CreateQueue(&qd, IID_IUnknown, (void**)&dq)) || !dq) return 7;

    // 2. Destination GPU buffer + fence
    D3D12_HEAP_PROPERTIES uhp = {}; uhp.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC brd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 64, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, D3D12_RESOURCE_FLAG_NONE };
    ID3D12Resource* gpuBuf = nullptr;
    dev->CreateCommittedResource(&uhp, D3D12_HEAP_FLAG_NONE, &brd, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&gpuBuf));
    ID3D12Fence* fence = nullptr;
    dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));

    char cpuHdr[16] = {};
    DSTORAGE_REQUEST r0 = { 0, DSTORAGE_REQUEST_SOURCE_FILE, file, 0, 16, DSTORAGE_REQUEST_DESTINATION_MEMORY, cpuHdr, nullptr, 0, 16, DSTORAGE_COMPRESSION_FORMAT_NONE };
    DSTORAGE_REQUEST r1 = { 0, DSTORAGE_REQUEST_SOURCE_FILE, file, 16, 6, DSTORAGE_REQUEST_DESTINATION_BUFFER, nullptr, gpuBuf, 0, 32, DSTORAGE_COMPRESSION_FORMAT_RLE_CUSTOM };
    dq->EnqueueRequest(&r0);
    dq->EnqueueRequest(&r1);
    dq->EnqueueSignal(fence, 42);
    dq->Submit();

    HRESULT qErr = E_FAIL; dq->RetrieveErrorRecord(&qErr);
    if (FAILED(qErr) || fence->GetCompletedValue() != 42 || strcmp(cpuHdr, hdr) != 0) return 8;

    uint8_t* mapped = nullptr; gpuBuf->Map(0, nullptr, (void**)&mapped);
    bool ok = (mapped[0] == 0xAA && mapped[9] == 0xAA && mapped[10] == 0x55 && mapped[21] == 0x55 && mapped[22] == 0xCC && mapped[31] == 0xCC);
    gpuBuf->Unmap(0, nullptr);
    if (!ok) return 9;

    dq->Release(); file->Release(); fence->Release(); gpuBuf->Release(); dev->Release();
    XGameRuntimeUninitialize();
    printf("[PHASE E3 DIRECTSTORAGE GATE] Streamed raw CPU header + RLE-decompressed GPU buffer + Fence(42) verified (rc=0)\n");
    return 0;
}

