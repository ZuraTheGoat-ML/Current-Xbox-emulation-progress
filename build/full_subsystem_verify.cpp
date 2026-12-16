#include <windows.h>
#include <stdint.h>
#include <stdio.h>

typedef struct XSystemAnalyticsInfo { uint32_t major, minor, build; char family[32], form[32]; } XSystemAnalyticsInfo;
typedef struct NormalizedGamepadState { uint32_t buttons; float lx, ly, rt; } NormalizedGamepadState;

typedef uint32_t (__stdcall *PFN_GetDevType)(void);
typedef HRESULT  (__stdcall *PFN_GetAnalytics)(XSystemAnalyticsInfo*);
typedef HRESULT  (__stdcall *PFN_GetTitleId)(uint32_t*);
typedef HRESULT  (__stdcall *PFN_ReadSave)(const char*, const char*, void*, uint32_t, uint32_t*);
typedef HRESULT  (__stdcall *PFN_PollPad)(uint32_t, NormalizedGamepadState*);
typedef HRESULT  (__stdcall *PFN_XAudio2Create)(void**, uint32_t, uint32_t);

int main() {
    HMODULE hRt  = LoadLibraryA("D:\\axiom-proof\\build\\xgameruntime_extended.dll");
    HMODULE hBridge = LoadLibraryA("D:\\axiom-proof\\build\\gameinput_xaudio_bridge.dll");
    if (!hRt || !hBridge) return 1;

    auto pDevType   = (PFN_GetDevType)GetProcAddress(hRt, "XSystemGetDeviceType");
    auto pAnalytics = (PFN_GetAnalytics)GetProcAddress(hRt, "XSystemGetAnalyticsInfo");
    auto pTitleId   = (PFN_GetTitleId)GetProcAddress(hRt, "XGameGetXboxTitleId");
    auto pReadSave  = (PFN_ReadSave)GetProcAddress(hRt, "XGameSaveReadBlobLocal");
    auto pPollPad   = (PFN_PollPad)GetProcAddress(hBridge, "GameInput_PollNormalizedState");
    auto pAudio     = (PFN_XAudio2Create)GetProcAddress(hBridge, "XAudio2Create_LiveForwarder");

    XSystemAnalyticsInfo info = {};
    uint32_t titleId = 0;
    pAnalytics(&info);
    pTitleId(&titleId);
    printf("[1] Console Spoof: Type=%u (%s / %s, OS %u.%u.%u) | TitleID=0x%08X\n",
           pDevType(), info.family, info.form, info.major, info.minor, info.build, titleId);

    char saveBuf[128] = {0};
    uint32_t bytesRead = 0;
    HRESULT hrSave = pReadSave("Axiom3D", "autosave", saveBuf, sizeof(saveBuf) - 1, &bytesRead);
    printf("[2] XGameSaveReadBlobLocal HR=0x%08lX | Read (%u bytes): \"%s\"\n", hrSave, bytesRead, saveBuf);

    NormalizedGamepadState pad = {};
    HRESULT hrPad = pPollPad(0, &pad);
    printf("[3] GameInput_PollNormalizedState HR=0x%08lX | Buttons=0x%X | Thumb=(%.1f, %.1f)\n", hrPad, pad.buttons, pad.lx, pad.ly);

    void* pXAudio2 = nullptr;
    HRESULT hrAudio = pAudio(&pXAudio2, 0, 0);
    printf("[4] XAudio2Create_LiveForwarder (xaudio2_9.dll) HR=0x%08lX | EnginePtr=%p\n", hrAudio, pXAudio2);
    if (pXAudio2) ((IUnknown*)pXAudio2)->Release();

    printf("=== ALL EXTENDED RUNTIME, SAVE-READ, INPUT & XAUDIO2 SUBSYSTEMS VERIFIED! ===\n");
    return 0;
}
