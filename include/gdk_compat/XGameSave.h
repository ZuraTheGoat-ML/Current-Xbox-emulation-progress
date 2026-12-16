#pragma once
#include "XAsync.h"

typedef struct XGameSaveProvider*  XGameSaveProviderHandle;
typedef struct XGameSaveContainer* XGameSaveContainerHandle;
typedef struct XGameSaveUpdate*    XGameSaveUpdateHandle;

struct XGameSaveBlobInfo { const char* name; uint32_t size; };
struct XGameSaveBlob     { XGameSaveBlobInfo info; uint8_t* data; };

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveInitializeProviderAsync(void* user, const char* configurationId, bool syncOnDemand, XAsyncBlock* asyncBlock);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveInitializeProviderResult(XAsyncBlock* asyncBlock, XGameSaveProviderHandle* provider);
AXIOM_GDK_API void    AXIOM_GDK_CALL XGameSaveCloseProvider(XGameSaveProviderHandle provider);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveCreateContainer(XGameSaveProviderHandle provider, const char* containerName, XGameSaveContainerHandle* containerContext);
AXIOM_GDK_API void    AXIOM_GDK_CALL XGameSaveCloseContainer(XGameSaveContainerHandle container);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveCreateUpdate(XGameSaveContainerHandle container, const char* containerDisplayName, XGameSaveUpdateHandle* updateContext);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveSubmitBlobWrite(XGameSaveUpdateHandle updateContext, const char* blobName, const uint8_t* data, size_t byteCount);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveSubmitUpdateAsync(XGameSaveUpdateHandle updateContext, XAsyncBlock* asyncBlock);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveSubmitUpdateResult(XAsyncBlock* asyncBlock);
AXIOM_GDK_API void    AXIOM_GDK_CALL XGameSaveCloseUpdate(XGameSaveUpdateHandle updateContext);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveReadBlobDataAsync(XGameSaveContainerHandle container, const char** blobNames, uint32_t countOfBlobs, XAsyncBlock* asyncBlock);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameSaveReadBlobDataResult(XAsyncBlock* asyncBlock, size_t blobsSize, XGameSaveBlob* blobData);
