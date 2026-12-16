#include "candidate.cpp"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
static WrappedD3D12Device dev, dev2;
int main() {
    void* P = (void*)0x1;
    CHECK(D3D12X_RegisterPhysicalHeap(nullptr, 0x1000, 0x1000, P) == E_INVALIDARG);
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x1000, 0x1000, nullptr) == E_INVALIDARG);
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x1000, 0, P) == E_INVALIDARG);

    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x1000, 0x1000, (void*)0xA1) == S_OK);
    CHECK(dev.heapTable[0].active && dev.heapTable[0].xboxBaseAddr == 0x1000 && dev.heapTable[0].sizeBytes == 0x1000 && dev.heapTable[0].pcD3D12Heap == (void*)0xA1);
    HRESULT dup = HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS);
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x1800, 0x1000, P) == dup);   // overlaps tail
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x0800, 0x1000, P) == dup);   // overlaps head
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x0000, 0x9000, P) == dup);   // contains it
    CHECK(!dev.heapTable[1].active);                                      // rejected ones leave no trace
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0x2000, 0x1000, (void*)0xB2) == S_OK);   // adjacent is fine
    CHECK(dev.heapTable[1].active && dev.heapTable[1].pcD3D12Heap == (void*)0xB2);
    CHECK(D3D12X_RegisterPhysicalHeap(&dev, 0xFFFFFFFFFFFFF000ULL, 0x2000, P) == E_INVALIDARG);  // wraps

    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i)
        CHECK(D3D12X_RegisterPhysicalHeap(&dev2, 0x100000ULL + (uint64_t)i * 0x1000, 0x1000, P) == S_OK);
    CHECK(D3D12X_RegisterPhysicalHeap(&dev2, 0x900000ULL, 0x1000, P) == E_OUTOFMEMORY);
    printf("PASS\n");
    return 0;
}
