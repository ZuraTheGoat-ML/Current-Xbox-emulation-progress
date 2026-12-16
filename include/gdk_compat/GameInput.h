#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - GameInput Header Boundary
// Sources:
//   - Microsoft Xbox-GDK-Samples/Samples/System/GameInputInterfacing/GameInputInterfacing.cpp
//   - Microsoft Xbox-GDK-Samples/Samples/System/AccessibilitySample/GameInputManager.cpp
//
// Strict ABI Boundary:
// - Declares verified POD structs, callback function pointer types, opaque interface forward declarations,
//   and the GameInputCreate entry point.
// - COM vtable layouts, IID GUIDs, and numeric GameInputKind / GameInputDeviceStatus enum constants are
//   intentionally omitted until verified against an authoritative retail GameInput.h SDK header.
#include "gamecore.h"

struct IGameInput;
struct IGameInputReading;
struct IGameInputDevice;
struct IGameInputDispatcher;
struct GameInputDeviceInfo;

typedef uint64_t GameInputCallbackToken;
typedef uint32_t GameInputKind;
typedef uint32_t GameInputDeviceStatus;
typedef uint32_t GameInputEnumerationKind;

// [ABI-VERIFIED] Device hotplug callback signature (GameInputManager::DeviceCallback)
typedef void (CALLBACK *GameInputDeviceCallback)(
    GameInputCallbackToken callbackToken,
    void* context,
    IGameInputDevice* device,
    uint64_t timestamp,
    GameInputDeviceStatus currentStatus,
    GameInputDeviceStatus previousStatus
);

// [ABI-VERIFIED] 28-byte POD gamepad state layout
struct GameInputGamepadState {
    uint32_t buttons;
    float leftTrigger, rightTrigger, leftThumbstickX, leftThumbstickY, rightThumbstickX, rightThumbstickY;
};

// [ABI-VERIFIED] Entry point exported by GameInput.dll / xgameruntime.dll
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL GameInputCreate(IGameInput** gameInput);
