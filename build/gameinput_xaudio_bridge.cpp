#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct NormalizedGamepadState {
    uint32_t buttons;     // Bitmask: A=1, B=2, X=4, Y=8, Start=16
    float leftThumbX;
    float leftThumbY;
    float rightTrigger;
} NormalizedGamepadState;

typedef HRESULT (__stdcall *PFN_XAudio2Create)(void** ppXAudio2, uint32_t Flags, uint32_t XAudio2Processor);

extern "C" __declspec(dllexport) HRESULT __stdcall GameInput_PollNormalizedState(uint32_t playerIndex, NormalizedGamepadState* outState) {
    if (!outState) return E_INVALIDARG;
    memset(outState, 0, sizeof(*outState));

    if ((GetAsyncKeyState(VK_RETURN) & 0x8000) || (GetAsyncKeyState(VK_SPACE) & 0x8000)) outState->buttons |= 1;
    if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) outState->buttons |= 2;
    if (GetAsyncKeyState(VK_LEFT) & 0x8000)   outState->leftThumbX = -1.0f;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000)  outState->leftThumbX = 1.0f;
    if (GetAsyncKeyState(VK_UP) & 0x8000)     outState->leftThumbY = 1.0f;
    if (GetAsyncKeyState(VK_DOWN) & 0x8000)   outState->leftThumbY = -1.0f;
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XAudio2Create_LiveForwarder(void** ppXAudio2, uint32_t flags, uint32_t processor) {
    if (!ppXAudio2) return E_INVALIDARG;
    HMODULE hModule = LoadLibraryA("xaudio2_9.dll");
    if (!hModule) return E_FAIL;
    auto fnCreate = (PFN_XAudio2Create)GetProcAddress(hModule, "XAudio2Create");
    if (!fnCreate) return E_FAIL;
    return fnCreate(ppXAudio2, flags, processor);
}
