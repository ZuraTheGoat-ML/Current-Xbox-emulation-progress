#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - DirectStorage (IDStorageFactoryX / Queue / File)
// Reference: Microsoft GDK dstorage_xs.h
#include <d3d12.h>
#include "gamecore.h"

enum DSTORAGE_REQUEST_SOURCE_TYPE      { DSTORAGE_REQUEST_SOURCE_FILE = 0, DSTORAGE_REQUEST_SOURCE_MEMORY = 1 };
enum DSTORAGE_REQUEST_DESTINATION_TYPE { DSTORAGE_REQUEST_DESTINATION_MEMORY = 0, DSTORAGE_REQUEST_DESTINATION_BUFFER = 1, DSTORAGE_REQUEST_DESTINATION_TEXTURE_REGION = 2 };
enum DSTORAGE_COMPRESSION_FORMAT       { DSTORAGE_COMPRESSION_FORMAT_NONE = 0, DSTORAGE_COMPRESSION_FORMAT_RLE_CUSTOM = 1 };

struct IDStorageFileX : public IUnknown {
    virtual void    STDMETHODCALLTYPE Close(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetFileInformation(BY_HANDLE_FILE_INFORMATION* info) = 0;
};

struct DSTORAGE_REQUEST {
    uint32_t Options;
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    IDStorageFileX* SourceFile;
    uint64_t SourceOffset;
    uint32_t SourceSize;
    DSTORAGE_REQUEST_DESTINATION_TYPE DestinationType;
    void* DestinationMemory;
    ID3D12Resource* DestinationResource;
    uint64_t DestinationOffset;
    uint32_t UncompressedSize;
    DSTORAGE_COMPRESSION_FORMAT CompressionFormat;
};

struct DSTORAGE_QUEUE_DESC {
    DSTORAGE_REQUEST_SOURCE_TYPE SourceType;
    uint16_t Capacity;
    int8_t Priority;
    const char* Name;
    ID3D12Device* Device;
};

struct IDStorageQueueX : public IUnknown {
    virtual void STDMETHODCALLTYPE EnqueueRequest(const DSTORAGE_REQUEST* request) = 0;
    virtual void STDMETHODCALLTYPE EnqueueSignal(ID3D12Fence* fence, uint64_t value) = 0;
    virtual void STDMETHODCALLTYPE Submit(void) = 0;
    virtual HRESULT STDMETHODCALLTYPE RetrieveErrorRecord(HRESULT* outHr) = 0;
};

struct IDStorageFactoryX : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE OpenFile(const wchar_t* path, REFIID riid, void** ppv) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateQueue(const DSTORAGE_QUEUE_DESC* desc, REFIID riid, void** ppv) = 0;
};

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL DStorageGetFactory(REFIID riid, void** ppv);
