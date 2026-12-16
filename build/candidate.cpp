#include <windows.h>
#include <stdint.h>
typedef uint64_t FRAME_TOKEN;
typedef struct WrappedD3D12Device {
    void* realPcDevice;
    HANDLE frameWaitable;   // borrowed from swapchain, NOT owned
    HANDLE fallbackTimer;   // owned, periodic ~16ms
    volatile LONG64 currentFrameToken;
} WrappedD3D12Device;
// Step 1: If !dev || !outNewToken return E_INVALIDARG
// Step 2: HANDLE h = dev->frameWaitable ? dev->frameWaitable : dev->fallbackTimer; if !h return E_FAIL
// Step 3: DWORD r = WaitForSingleObject(h, timeoutMs)
// Step 4: If r == WAIT_TIMEOUT return HRESULT_FROM_WIN32(ERROR_TIMEOUT); if r != WAIT_OBJECT_0 return E_FAIL
// Step 5: LONG64 t = InterlockedIncrement64(&dev->currentFrameToken)
// Step 6: *outNewToken = (FRAME_TOKEN)t; return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall D3D12X_WaitFrameEventX(WrappedD3D12Device* dev, uint32_t timeoutMs, FRAME_TOKEN* outNewToken) {
    if (!dev || !outNewToken) return E_INVALIDARG;
    HANDLE h = dev->frameWaitable ? dev->frameWaitable : dev->fallbackTimer;
    DWORD r = WaitForSingleObject(h, timeoutMs);
    if (r == WAIT_TIMEOUT) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (r != WAIT_OBJECT_0) return E_FAIL;
    LONG64 t = InterlockedIncrement64(&dev->currentFrameToken);
    *outNewToken = (FRAME_TOKEN)t;
    return S_OK;
}
