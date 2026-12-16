#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct XTaskQueueObject* XTaskQueueHandle;
typedef struct XAsyncBlock XAsyncBlock;
typedef void (__stdcall *XAsyncCompletionRoutine)(XAsyncBlock* asyncBlock);

struct XAsyncBlock {
    XTaskQueueHandle queue;
    void* context;
    XAsyncCompletionRoutine callback;
    uint8_t internal[32];
};

typedef struct AsyncSlotRecord {
    XAsyncBlock* block;
    HRESULT status;
    void* resultHandle;
    bool inUse;
} AsyncSlotRecord;

#define MAX_ASYNC_SLOTS 128
static AsyncSlotRecord g_AsyncTable[MAX_ASYNC_SLOTS] = {};
static uint64_t g_MockUserHandle = 0x0009000012345678ULL;
static uint64_t g_MockSaveProvider = 0x000000005AFE0001ULL;

extern "C" __declspec(dllexport) HRESULT __stdcall XAsync_ScheduleCompletion(XAsyncBlock* asyncBlock, void* resultHandle) {
    if (!asyncBlock) return E_INVALIDARG;
    for (uint32_t i = 0; i < MAX_ASYNC_SLOTS; ++i) {
        if (!g_AsyncTable[i].inUse) {
            g_AsyncTable[i] = { asyncBlock, S_OK, resultHandle, true };
            if (asyncBlock->callback) asyncBlock->callback(asyncBlock);
            return S_OK;
        }
    }
    return E_OUTOFMEMORY;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddAsync(uint32_t, XAsyncBlock* asyncBlock) {
    if (!asyncBlock) return E_INVALIDARG;
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockUserHandle);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddResult(XAsyncBlock* asyncBlock, void** newUser) {
    if (!asyncBlock || !newUser) return E_INVALIDARG;
    for (uint32_t i = 0; i < MAX_ASYNC_SLOTS; ++i) {
        if (g_AsyncTable[i].inUse && g_AsyncTable[i].block == asyncBlock) {
            *newUser = g_AsyncTable[i].resultHandle;
            g_AsyncTable[i].inUse = false;
            return g_AsyncTable[i].status;
        }
    }
    return E_PENDING;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveInitializeProviderAsync(void*, const char*, bool, XAsyncBlock* asyncBlock) {
    if (!asyncBlock) return E_INVALIDARG;
    CreateDirectoryA("D:\\XboxSaves", NULL);
    return XAsync_ScheduleCompletion(asyncBlock, (void*)&g_MockSaveProvider);
}

extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveInitializeProviderResult(XAsyncBlock* asyncBlock, void** outProvider) {
    if (!asyncBlock || !outProvider) return E_INVALIDARG;
    for (uint32_t i = 0; i < MAX_ASYNC_SLOTS; ++i) {
        if (g_AsyncTable[i].inUse && g_AsyncTable[i].block == asyncBlock) {
            *outProvider = g_AsyncTable[i].resultHandle;
            g_AsyncTable[i].inUse = false;
            return g_AsyncTable[i].status;
        }
    }
    return E_PENDING;
}
