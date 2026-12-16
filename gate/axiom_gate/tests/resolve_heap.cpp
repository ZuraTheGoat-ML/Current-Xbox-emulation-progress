#include "candidate.cpp"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
static WrappedD3D12Device dev;
int main() {
    void* h = nullptr; uint64_t off = 0xDEAD;
    dev.heapTable[3] = { 0x1000, 0x1000, (void*)0xA1, true };
    dev.heapTable[7] = { 0x9000, 0x2000, (void*)0xB2, true };
    dev.heapTable[1] = { 0x5000, 0x1000, (void*)0xC3, false };          // inactive: must be ignored
    dev.heapTable[9] = { 0xFFFFFFFFFFFFF000ULL, 0x1000, (void*)0xD4, true }; // top of address space

    CHECK(D3D12X_ResolvePlacedResourceAddress(nullptr, 0x1000, &h, &off) == E_INVALIDARG);
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x1000, nullptr, &off) == E_INVALIDARG);
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x1000, &h, nullptr) == E_INVALIDARG);

    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x1000, &h, &off) == S_OK && h == (void*)0xA1 && off == 0);
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x1FFF, &h, &off) == S_OK && h == (void*)0xA1 && off == 0xFFF);
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0xA800, &h, &off) == S_OK && h == (void*)0xB2 && off == 0x1800);

    HRESULT nf = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x0FFF, &h, &off) == nf);   // just below
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x2000, &h, &off) == nf);   // one past end
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0x5000, &h, &off) == nf);   // inactive slot
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0xFFFFFFFFFFFFFFFFULL, &h, &off) == S_OK && off == 0xFFF); // no overflow
    CHECK(D3D12X_ResolvePlacedResourceAddress(&dev, 0, &h, &off) == nf);
    printf("PASS\n");
    return 0;
}
