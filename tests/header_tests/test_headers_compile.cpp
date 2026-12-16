#include "gamecore.h"
#include "XGameRuntimeInit.h"
#include "d3d12_x.h"
#include "d3d12_xs.h"
#include <stdio.h>

int main(void) {
    D3D12XBOX_FRAME_PIPELINE_TOKEN token = D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL;
    D3D12XBOX_CREATE_DEVICE_PARAMETERS* devParams = nullptr;
    D3D12XBOX_PRESENT_PLANE_PARAMETERS* planeParams = nullptr;
    if (token != 0ULL || devParams != nullptr || planeParams != nullptr) return 1;
    printf("[MILESTONE 1] Header-only coexistence with Windows/D3D12/DXGI under C++14 passed (rc=0)\n");
    return 0;
}
