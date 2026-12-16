#include <windows.h>
#include <stdint.h>
#include <stdio.h>

static const GUID IID_ID3D12Device_Local = { 0x189819f1, 0x1db6, 0x4b57, { 0xbe, 0x54, 0x18, 0x21, 0x33, 0x9b, 0x85, 0xf7 } };

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t minFeatureLevel, REFIID riid, void** ppDevice);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetDefaultUser(void** outUser);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetGamertag(void* user, size_t size, char* buffer, size_t* written);

int main() {
    printf("[mock_xbox_game.exe] Booting external Xbox GameCore PE binary...\n");
    void* dev = NULL;
    HRESULT hr = D3D12CreateDeviceX_Live(0xb000, IID_ID3D12Device_Local, &dev);
    printf("[mock_xbox_game.exe] GPU Device HR = 0x%08lX | Proxy = %p\n", hr, dev);

    void* user = NULL;
    char tag[32] = {0};
    size_t len = 0;
    XUserGetDefaultUser(&user);
    XUserGetGamertag(user, sizeof(tag), tag, &len);
    printf("[mock_xbox_game.exe] Signed in as: %s\n", tag);
    return 0;
}
