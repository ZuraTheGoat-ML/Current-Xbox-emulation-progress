#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t, REFIID, void**);

typedef struct GameInputGamepadState { uint32_t buttons; float lt, rt, lx, ly, rx, ry; } GameInputGamepadState;
struct IGameInputReading; struct IGameInput;
typedef struct IGameInputReading_Vtbl {
    HRESULT (__stdcall *QI)(IGameInputReading*, REFIID, void**);
    ULONG   (__stdcall *AddRef)(IGameInputReading*);
    ULONG   (__stdcall *Release)(IGameInputReading*);
    uint32_t(__stdcall *GetInputKind)(IGameInputReading*);
    uint64_t(__stdcall *GetTimestamp)(IGameInputReading*);
    bool    (__stdcall *GetGamepadState)(IGameInputReading*, GameInputGamepadState*);
} IGameInputReading_Vtbl;
struct IGameInputReading { IGameInputReading_Vtbl* lpVtbl; };

typedef struct IGameInput_Vtbl {
    HRESULT (__stdcall *QI)(IGameInput*, REFIID, void**);
    ULONG   (__stdcall *AddRef)(IGameInput*);
    ULONG   (__stdcall *Release)(IGameInput*);
    uint64_t(__stdcall *GetCurrentTimestamp)(IGameInput*);
    HRESULT (__stdcall *GetCurrentReading)(IGameInput*, uint32_t, void*, IGameInputReading**);
} IGameInput_Vtbl;
struct IGameInput { IGameInput_Vtbl* lpVtbl; };

extern "C" __declspec(dllimport) HRESULT __stdcall GameInputCreate(IGameInput**);

int main() {
    // 1. Call standard C++ ID3D12Device::CreateCommittedResource (Vtable Slot 27) on the ComVtableProxy!
    ID3D12Device* devProxy = nullptr;
    D3D12CreateDeviceX_Live(D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&devProxy));

    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT };
    D3D12_RESOURCE_DESC xboxTex = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 1280, 720, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, (D3D12_TEXTURE_LAYOUT)0x104, (D3D12_RESOURCE_FLAGS)0x80000001 };
    ID3D12Resource* tex = nullptr;
    // Standard C++ COM vtable call -> transparently routes through D3D12X_CreateCommittedResourceX!
    HRESULT hrTex = devProxy->CreateCommittedResource(&hp, (D3D12_HEAP_FLAGS)0x80000000, &xboxTex, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&tex));
    printf("[1] Standard ID3D12Device::CreateCommittedResource (Vtable Slot 27 Hook) HR=0x%08lX | VRAM Ptr=%p\n", hrTex, tex);

    // 2. Call standard GameInputCreate -> IGameInput::GetCurrentReading -> IGameInputReading::GetGamepadState via COM Vtables!
    IGameInput* gi = nullptr;
    HRESULT hrGi = GameInputCreate(&gi);
    IGameInputReading* reading = nullptr;
    HRESULT hrRead = gi->lpVtbl->GetCurrentReading(gi, 0x8, nullptr, &reading);
    GameInputGamepadState pad = {};
    bool ok = reading->lpVtbl->GetGamepadState(reading, &pad);
    printf("[2] Binary COM GameInputCreate HR=0x%08lX | GetCurrentReading HR=0x%08lX | GetGamepadState=%d (Buttons=0x%X)\n",
           hrGi, hrRead, ok, pad.buttons);

    reading->lpVtbl->Release(reading);
    gi->lpVtbl->Release(gi);
    if (tex) tex->Release();
    return 0;
}
