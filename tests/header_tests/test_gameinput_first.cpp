#include "GameInput.h"
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>

static_assert(sizeof(GameInputCallbackToken) == 8, "Token size");
static_assert(sizeof(GameInputGamepadState) == 28, "Gamepad state size");

int main() {
    GameInputGamepadState state = {};
    IGameInput* input = nullptr;
    return (state.buttons == 0 && input == nullptr) ? 0 : 1;
}
