#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - XSystem Hardware Profile & XMem Aligned Allocator
#include "gamecore.h"

enum XSystemDeviceType {
    XSystemDeviceType_Unknown = 0,
    XSystemDeviceType_Pc = 1,
    XSystemDeviceType_XboxOne = 2,
    XSystemDeviceType_XboxOneS = 3,
    XSystemDeviceType_XboxOneX = 4,
    XSystemDeviceType_XboxOneXDevkit = 5,
    XSystemDeviceType_XboxScarlettLockhart = 6, // Xbox Series S
    XSystemDeviceType_XboxScarlettAnaconda = 7, // Xbox Series X
    XSystemDeviceType_XboxScarlettDevkit = 8
};

struct XSystemAnalyticsInfo {
    uint32_t osVersion[4];
    uint32_t hostingOsVersion[4];
    char family[64];
    char form[64];
};

AXIOM_GDK_API XSystemDeviceType AXIOM_GDK_CALL XSystemGetDeviceType(void);
AXIOM_GDK_API XSystemAnalyticsInfo AXIOM_GDK_CALL XSystemGetAnalyticsInfo(void);
AXIOM_GDK_API void* AXIOM_GDK_CALL XMemAlloc(size_t size, uint64_t attributes);
AXIOM_GDK_API void  AXIOM_GDK_CALL XMemFree(void* address, uint64_t attributes);
AXIOM_GDK_API void* AXIOM_GDK_CALL XMemAllocDefault(size_t size, uint64_t attributes);
AXIOM_GDK_API void  AXIOM_GDK_CALL XMemFreeDefault(void* address, uint64_t attributes);
