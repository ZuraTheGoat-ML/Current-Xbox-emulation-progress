#include "XPackage.h"
#include <stdio.h>
#include <string.h>

static uint32_t g_EnumCount = 0;
static bool CALLBACK OnEnumPkg(void*, const XPackageDetails* det) {
    if (det && det->packageIdentifier) ++g_EnumCount;
    return true;
}

int main(void) {
    // 1. Negative contract checks
    if (XPackageMountWithUiAsync(nullptr, nullptr) != E_INVALIDARG) return 1;
    if (XPackageEnumeratePackages(XPackageKind_Content, XPackageEnumerationScope_ThisAndRelated, nullptr, nullptr) != E_INVALIDARG) return 2;

    // 2. Enumerate DLC packages & query chunk availability
    if (FAILED(XPackageEnumeratePackages(XPackageKind_Content, XPackageEnumerationScope_ThisAndRelated, nullptr, OnEnumPkg)) || g_EnumCount != 1) return 3;
    XPackageChunkSelector sel = { "tag", "campaign_act2", 2 };
    XPackageChunkAvailability avail = XPackageChunkAvailability_Unavailable;
    if (FAILED(XPackageFindChunkAvailability("DLC_EXPANSION_01", 1, &sel, &avail)) || avail != XPackageChunkAvailability_Ready) return 4;

    // 3. Mount DLC package & verify mount path file I/O
    XAsyncBlock ab = {};
    if (FAILED(XPackageMountWithUiAsync("DLC_EXPANSION_01", &ab))) return 5;
    XPackageMountHandle mnt = nullptr;
    if (FAILED(XPackageMountWithUiResult(&ab, &mnt)) || !mnt) return 6;

    size_t pathSz = 0;
    if (FAILED(XPackageGetMountPathSize(mnt, &pathSz)) || pathSz == 0) return 7;
    char mountPath[MAX_PATH] = {};
    if (FAILED(XPackageGetMountPath(mnt, sizeof(mountPath), mountPath))) return 8;

    char assetFile[MAX_PATH] = {};
    sprintf_s(assetFile, "%s\\chunk2.pak", mountPath);
    FILE* fp = nullptr;
    if (fopen_s(&fp, assetFile, "wb") != 0 || !fp) return 9;
    fwrite("PAK2", 1, 4, fp);
    fclose(fp);

    XPackageCloseMountHandle(mnt);
    printf("[PHASE E2 XPACKAGE GATE] DLC mounted at '%s' + chunk availability Ready (rc=0)\n", mountPath);
    return 0;
}
