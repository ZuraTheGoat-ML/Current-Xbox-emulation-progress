#include "XGameRuntimeInit.h"
#include "GameInput.h"
#include "d3d12_xs.h"
#include <stdio.h>

int main(void) {
    // 1. Negative contract checks (null out-pointers must return E_INVALIDARG)
    if (GameInputCreate(nullptr) != E_INVALIDARG) return 1;
    if (D3D12XboxCreateDevice(nullptr, nullptr, IID_ID3D12Device, nullptr) != E_INVALIDARG) return 2;

    // 2. XGameRuntimeInitialize / XGameRuntimeUninitialize lifecycle
    if (FAILED(XGameRuntimeInitialize())) return 3;

    // 3. GameInputCreate forwarding to build\gameinput.dll
    IGameInput* pInput = nullptr;
    if (FAILED(GameInputCreate(&pInput)) || !pInput) return 4;
    ((IUnknown*)pInput)->Release();

    // 4. D3D12XboxCreateDevice forwarding to build\d3d12_x.dll -> live ID3D12Device
    ID3D12Device* pDevice = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&pDevice))) || !pDevice) return 5;
    pDevice->Release();

    XGameRuntimeUninitialize();
    printf("[MILESTONE 3] Bridge positive & negative integration checks passed (rc=0)\n");
    return 0;
}
