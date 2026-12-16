#include "xsystem_xmem.h"
#include <malloc.h>
#include <string.h>

XSystemDeviceType AXIOM_GDK_CALL XSystemGetDeviceType(void) {
    return XSystemDeviceType_XboxScarlettAnaconda; // Report Xbox Series X hardware profile
}

XSystemAnalyticsInfo AXIOM_GDK_CALL XSystemGetAnalyticsInfo(void) {
    XSystemAnalyticsInfo info = {};
    info.osVersion[0] = 10; info.osVersion[1] = 0; info.osVersion[2] = 25398; info.osVersion[3] = 1000;
    strcpy_s(info.family, "Windows.Xbox");
    strcpy_s(info.form, "XboxSeriesX");
    return info;
}

void* AXIOM_GDK_CALL XMemAllocDefault(size_t size, uint64_t) {
    if (size == 0) size = 16;
    void* ptr = _aligned_malloc(size, 64); // 64-byte cache-line aligned for Xbox SIMD/GPU buffers
    if (ptr) memset(ptr, 0, size);
    return ptr;
}

void AXIOM_GDK_CALL XMemFreeDefault(void* address, uint64_t) {
    if (address) _aligned_free(address);
}

void* AXIOM_GDK_CALL XMemAlloc(size_t size, uint64_t attributes) {
    return XMemAllocDefault(size, attributes);
}

void AXIOM_GDK_CALL XMemFree(void* address, uint64_t attributes) {
    XMemFreeDefault(address, attributes);
}
