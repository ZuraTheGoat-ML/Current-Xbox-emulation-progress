#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - XPackage DLC & Chunk Mounting
// Reference: Microsoft GDK XPackage.h
#include "XAsync.h"

typedef struct XPackageMount* XPackageMountHandle;

enum XPackageKind {
    XPackageKind_Game = 0,
    XPackageKind_Content = 1
};

enum XPackageEnumerationScope {
    XPackageEnumerationScope_ThisOnly = 0,
    XPackageEnumerationScope_ThisAndRelated = 1
};

enum XPackageChunkAvailability {
    XPackageChunkAvailability_Ready = 0,
    XPackageChunkAvailability_Pending = 1,
    XPackageChunkAvailability_Installable = 2,
    XPackageChunkAvailability_Unavailable = 3
};

struct XPackageDetails {
    const char* packageIdentifier;
    const char* version;
    XPackageKind kind;
    const char* displayName;
    const char* description;
    const char* publisher;
    const char* storeId;
    bool installing;
    uint32_t index;
    uint32_t count;
};

struct XPackageChunkSelector {
    const char* type;
    const char* tag;
    uint32_t id;
};

typedef bool (CALLBACK *XPackageEnumerationCallback)(void* context, const XPackageDetails* details);

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XPackageMountWithUiAsync(const char* packageIdentifier, XAsyncBlock* asyncBlock);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XPackageMountWithUiResult(XAsyncBlock* asyncBlock, XPackageMountHandle* mount);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XPackageGetMountPathSize(XPackageMountHandle mount, size_t* pathSize);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XPackageGetMountPath(XPackageMountHandle mount, size_t pathSize, char* path);
AXIOM_GDK_API void    AXIOM_GDK_CALL XPackageCloseMountHandle(XPackageMountHandle mount);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XPackageFindChunkAvailability(const char* packageIdentifier, uint32_t selectorCount, const XPackageChunkSelector* selectors, XPackageChunkAvailability* availability);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XPackageEnumeratePackages(XPackageKind kind, XPackageEnumerationScope scope, void* context, XPackageEnumerationCallback callback);
