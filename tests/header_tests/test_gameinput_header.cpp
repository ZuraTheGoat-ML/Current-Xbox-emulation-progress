#include "GameInput.h"
#include "GameInput.h"
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include "GameInput.h"
#include "gamecore.h"
#include "XGameRuntimeInit.h"
#include "d3d12_x.h"
#include "d3d12_xs.h"
#include <stddef.h>
#include <stdio.h>

static_assert(sizeof(GameInputCallbackToken) == 8, "Token must be 64-bit");
static_assert(sizeof(GameInputGamepadState) == 28, "GamepadState must be 28 bytes");
static_assert(offsetof(GameInputGamepadState, buttons) == 0, "buttons offset");
static_assert(offsetof(GameInputGamepadState, rightThumbstickY) == 24, "rightThumbstickY offset");

int main(void) {
    IGameInput* pIn = nullptr; IGameInputReading* pRd = nullptr; GameInputGamepadState pad = {};
    HRESULT (__stdcall *fn)(IGameInput**) = nullptr; (void)fn;
    if (pIn || pRd || pad.buttons != 0 || fn != nullptr) return 1;
    printf("[MILESTONE 2] GameInput.h C++14 coexistence, include-order, guard, and POD layout checks passed (rc=0)\n");
    return 0;
}




