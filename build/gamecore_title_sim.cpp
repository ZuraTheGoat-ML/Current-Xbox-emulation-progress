#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

typedef struct XAsyncBlock XAsyncBlock;
typedef void (__stdcall *XAsyncCompletionRoutine)(XAsyncBlock*);
struct XAsyncBlock { void* queue; void* context; XAsyncCompletionRoutine callback; uint8_t internal[32]; };

extern "C" __declspec(dllimport) HRESULT __stdcall XUserAddAsync(uint32_t, XAsyncBlock*);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserAddResult(XAsyncBlock*, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameLicenseCheckAsync(uint32_t, XAsyncBlock*);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameLicenseCheckResult(XAsyncBlock*, bool*);
extern "C" __declspec(dllimport) HRESULT __stdcall XSystemGetAppSpecificDeviceId(size_t, char*, size_t*);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveCreateContainer(void*, const char*, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveReadBlobData(void*, const char**, uint32_t*, size_t, void*);

struct IXAudio2; struct IGameInput;
extern "C" __declspec(dllimport) HRESULT __stdcall XAudio2Create(IXAudio2**, uint32_t, uint32_t);
extern "C" __declspec(dllimport) HRESULT __stdcall GameInputCreate(IGameInput**);

static void* g_User = nullptr; static bool g_Licensed = false;
static void __stdcall OnUser(XAsyncBlock* ab) { XUserAddResult(ab, &g_User); }
static void __stdcall OnLic(XAsyncBlock* ab)  { XGameLicenseCheckResult(ab, &g_Licensed); }

int main() {
    char devId[32] = {}; XSystemGetAppSpecificDeviceId(sizeof(devId), devId, nullptr);
    XAsyncBlock uAb = { nullptr, nullptr, OnUser, {} }; XUserAddAsync(0, &uAb);
    XAsyncBlock lAb = { nullptr, nullptr, OnLic, {} };  XGameLicenseCheckAsync(0x1A2B3C4D, &lAb);

    // Standard D3D12CreateDevice -> transparently intercepted by loader.exe IAT hook -> AxiomDevice!
    ID3D12Device* dev = nullptr;
    D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    D3D12_HEAP_DESC hd = { 65536, { D3D12_HEAP_TYPE_DEFAULT }, 0, (D3D12_HEAP_FLAGS)(0x80000000 | D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS) };
    ID3D12Heap* heap = nullptr; HRESULT hHeap = dev->CreateHeap(&hd, IID_PPV_ARGS(&heap));

    IXAudio2* xa2 = nullptr; HRESULT hAudio = XAudio2Create(&xa2, 0, 0);
    IGameInput* gi = nullptr; HRESULT hInput = GameInputCreate(&gi);

    void* saveCont = nullptr; XGameSaveCreateContainer(nullptr, "CampaignSlot0", &saveCont);
    const char* blobNames[1] = { "WorldState" }; uint32_t cnt = 1; uint8_t buf[512] = {};
    HRESULT hSave = XGameSaveReadBlobData(saveCont, blobNames, &cnt, sizeof(buf), buf);

    printf("[GAMECORE BOOT SIM] DevID=%s | XUID=0x%llX | Licensed=%d | IAT_Heap=0x%08lX | COM_Audio=0x%08lX | COM_Input=0x%08lX | SaveLoad=0x%08lX\n",
           devId, *(uint64_t*)g_User, g_Licensed, hHeap, hAudio, hInput, hSave);
    return 0;
}
