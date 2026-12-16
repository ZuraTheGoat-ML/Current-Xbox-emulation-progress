#include <windows.h>
#include <stdint.h>
#include <stdio.h>

typedef struct XAsyncBlock XAsyncBlock;
typedef void (__stdcall *XAsyncCompletionRoutine)(XAsyncBlock*);
struct XAsyncBlock { void* queue; void* context; XAsyncCompletionRoutine callback; uint8_t internal[32]; };

extern "C" __declspec(dllimport) HRESULT __stdcall XUserAddAsync(uint32_t, XAsyncBlock*);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserAddResult(XAsyncBlock*, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveInitializeProviderAsync(void*, const char*, bool, XAsyncBlock*);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveInitializeProviderResult(XAsyncBlock*, void**);

static void __stdcall OnUserSignedIn(XAsyncBlock* ab) {
    void* userHandle = nullptr;
    HRESULT hr = XUserAddResult(ab, &userHandle);
    printf("[Callback 1] XUserAddResult HR=0x%08lX | UserHandle=%p (XUID=0x%llX)\n", hr, userHandle, *(uint64_t*)userHandle);
}

static void __stdcall OnSaveProviderReady(XAsyncBlock* ab) {
    void* provider = nullptr;
    HRESULT hr = XGameSaveInitializeProviderResult(ab, &provider);
    printf("[Callback 2] XGameSaveInitializeProviderResult HR=0x%08lX | Provider=%p (ID=0x%llX)\n", hr, provider, *(uint64_t*)provider);
}

int main() {
    XAsyncBlock userAsync = { nullptr, nullptr, OnUserSignedIn, {} };
    XUserAddAsync(0, &userAsync);

    XAsyncBlock saveAsync = { nullptr, nullptr, OnSaveProviderReady, {} };
    XGameSaveInitializeProviderAsync(nullptr, "00000000-0000-0000-0000-00001A2B3C4D", false, &saveAsync);
    return 0;
}
