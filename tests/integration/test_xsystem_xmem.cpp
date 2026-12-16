#include "xsystem_xmem.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    if (XSystemGetDeviceType() != XSystemDeviceType_XboxScarlettAnaconda) return 1;
    XSystemAnalyticsInfo info = XSystemGetAnalyticsInfo();
    if (strcmp(info.family, "Windows.Xbox") != 0 || strcmp(info.form, "XboxSeriesX") != 0) return 2;

    void* p = XMemAlloc(4096, 0x00000001ULL);
    if (!p || (((uintptr_t)p & 63u) != 0)) return 3;
    memset(p, 0x5A, 4096);
    XMemFree(p, 0x00000001ULL);

    printf("[PHASE G2 XSYSTEM + XMEM GATE] Console=%s (%s) | 64B-aligned XMemAlloc/XMemFree verified (rc=0)\n", info.family, info.form);
    return 0;
}
