#include "dstorage_x.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

class AxiomDStorageFile final : public IDStorageFileX {
public:
    HANDLE hFile; LONG ref;
    AxiomDStorageFile(HANDLE h) : hFile(h), ref(1) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown)) { *b = this; AddRef(); return S_OK; } return E_NOINTERFACE; }
    ULONG   STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&ref); }
    ULONG   STDMETHODCALLTYPE Release() override { ULONG r = InterlockedDecrement(&ref); if (!r) { Close(); delete this; } return r; }
    void    STDMETHODCALLTYPE Close(void) override { if (hFile != INVALID_HANDLE_VALUE) { CloseHandle(hFile); hFile = INVALID_HANDLE_VALUE; } }
    HRESULT STDMETHODCALLTYPE GetFileInformation(BY_HANDLE_FILE_INFORMATION* info) override {
        if (!info || hFile == INVALID_HANDLE_VALUE) return E_INVALIDARG;
        return GetFileInformationByHandle(hFile, info) ? S_OK : HRESULT_FROM_WIN32(GetLastError());
    }
};

struct QueuedOp { bool isSignal; DSTORAGE_REQUEST req; ID3D12Fence* fence; uint64_t val; };

class AxiomDStorageQueue final : public IDStorageQueueX {
public:
    QueuedOp ops[64]; uint32_t count; HRESULT lastError; LONG ref;
    AxiomDStorageQueue() : count(0), lastError(S_OK), ref(1) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown)) { *b = this; AddRef(); return S_OK; } return E_NOINTERFACE; }
    ULONG   STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&ref); }
    ULONG   STDMETHODCALLTYPE Release() override { ULONG r = InterlockedDecrement(&ref); if (!r) delete this; return r; }
    void    STDMETHODCALLTYPE EnqueueRequest(const DSTORAGE_REQUEST* r) override { if (r && count < 64) { ops[count].isSignal = false; ops[count].req = *r; ++count; } }
    void    STDMETHODCALLTYPE EnqueueSignal(ID3D12Fence* f, uint64_t v) override { if (f && count < 64) { ops[count].isSignal = true; ops[count].fence = f; ops[count].val = v; ++count; } }
    HRESULT STDMETHODCALLTYPE RetrieveErrorRecord(HRESULT* outHr) override { if (!outHr) return E_INVALIDARG; *outHr = lastError; return S_OK; }
    void    STDMETHODCALLTYPE Submit(void) override {
        for (uint32_t i = 0; i < count; ++i) {
            if (ops[i].isSignal) { ops[i].fence->Signal(ops[i].val); continue; }
            DSTORAGE_REQUEST& r = ops[i].req;
            uint8_t* raw = (uint8_t*)malloc(r.SourceSize ? r.SourceSize : 1);
            if (!raw) { lastError = E_OUTOFMEMORY; continue; }
            if (r.SourceType == DSTORAGE_REQUEST_SOURCE_FILE && r.SourceFile) {
                AxiomDStorageFile* f = (AxiomDStorageFile*)r.SourceFile;
                OVERLAPPED ov = {}; ov.Offset = (DWORD)(r.SourceOffset & 0xFFFFFFFFULL); ov.OffsetHigh = (DWORD)(r.SourceOffset >> 32);
                DWORD br = 0;
                if (!ReadFile(f->hFile, raw, r.SourceSize, &br, &ov) || br != r.SourceSize) { lastError = E_FAIL; free(raw); continue; }
            }
            uint8_t* finalBuf = raw; size_t finalSz = r.SourceSize;
            if (r.CompressionFormat == DSTORAGE_COMPRESSION_FORMAT_RLE_CUSTOM && r.UncompressedSize > 0) {
                finalBuf = (uint8_t*)malloc(r.UncompressedSize);
                size_t si = 0, di = 0;
                while (si + 1 < r.SourceSize && di < r.UncompressedSize) {
                    uint8_t run = raw[si], val = raw[si + 1]; si += 2;
                    for (uint8_t k = 0; k < run && di < r.UncompressedSize; ++k) finalBuf[di++] = val;
                }
                finalSz = di; free(raw);
            }
            if (r.DestinationType == DSTORAGE_REQUEST_DESTINATION_MEMORY && r.DestinationMemory) {
                memcpy(r.DestinationMemory, finalBuf, finalSz);
            } else if (r.DestinationType == DSTORAGE_REQUEST_DESTINATION_BUFFER && r.DestinationResource) {
                void* mapped = nullptr;
                if (SUCCEEDED(r.DestinationResource->Map(0, nullptr, &mapped)) && mapped) {
                    memcpy((uint8_t*)mapped + r.DestinationOffset, finalBuf, finalSz);
                    r.DestinationResource->Unmap(0, nullptr);
                }
            }
            free(finalBuf);
        }
        count = 0;
    }
};

class AxiomDStorageFactory : public IDStorageFactoryX {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown)) { *b = this; AddRef(); return S_OK; } return E_NOINTERFACE; }
    ULONG   STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG   STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE OpenFile(const wchar_t* path, REFIID, void** ppv) override {
        if (!path || !ppv) return E_INVALIDARG;
        HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) return HRESULT_FROM_WIN32(GetLastError());
        *ppv = new AxiomDStorageFile(h);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE CreateQueue(const DSTORAGE_QUEUE_DESC* desc, REFIID, void** ppv) override {
        if (!desc || !ppv) return E_INVALIDARG;
        *ppv = new AxiomDStorageQueue();
        return S_OK;
    }
};

static AxiomDStorageFactory g_DStorageFactory;
HRESULT AXIOM_GDK_CALL DStorageGetFactory(REFIID, void** ppv) {
    if (!ppv) return E_INVALIDARG;
    *ppv = &g_DStorageFactory;
    return S_OK;
}

