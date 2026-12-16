#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - GameInput Header Boundary
// Source Reference: Microsoft Xbox-GDK-Samples (Samples/System/GameInputInterfacing/GameInputInterfacing.cpp)
// COM vtable layouts, IID GUIDs, and enum constants are intentionally omitted pending retail GameInput.h verification.
#include "gamecore.h"

struct IGameInput;
struct IGameInputReading;
struct IGameInputDevice;
struct IGameInputDispatcher;
typedef uint64_t GameInputCallbackToken;

struct GameInputGamepadState {
    uint32_t buttons;
    float leftTrigger, rightTrigger, leftThumbstickX, leftThumbstickY, rightThumbstickX, rightThumbstickY;
};

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL GameInputCreate(IGameInput** gameInput);
