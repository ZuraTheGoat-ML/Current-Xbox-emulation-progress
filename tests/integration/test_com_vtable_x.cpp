#include "XGameRuntimeInit.h"
#include "d3d12_xs.h"
#include <stdio.h>

int main(void) {
    if (AxiomGdk_CreateDeviceX_COM(nullptr) != E_INVALIDARG) return 1;
    if (FAILED(XGameRuntimeInitialize())) return 2;

    IAxiomD3D12DeviceX* devX = nullptr;
    if (FAILED(AxiomGdk_CreateDeviceX_COM(&devX)) || !devX) return 3;

    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    IAxiomD3D12CommandQueueX* queueX = nullptr;
    if (FAILED(devX->CreateCommandQueue(&qd, IID_ID3D12CommandQueue, (void**)&queueX)) || !queueX) return 4;

    if (FAILED(devX->SetFrameIntervalX(nullptr, D3D12XBOX_FRAME_INTERVAL_60_HZ, 1, 0))) return 5;
    if (FAILED(devX->ScheduleFrameEventX(D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0))) return 6;

    D3D12XBOX_FRAME_PIPELINE_TOKEN tok = D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL;
    if (FAILED(devX->WaitFrameEventX(D3D12XBOX_FRAME_EVENT_ORIGIN, 1000, nullptr, 0, &tok)) || tok == 0ULL) return 7;
    if (FAILED(queueX->PresentX(0, nullptr, nullptr))) return 8;

    queueX->Release();
    devX->Release();
    XGameRuntimeUninitialize();
    printf("[PHASE A COM VTABLE GATE] devX->WaitFrameEventX + queueX->PresentX native COM calls passed (token=%llu, rc=0)\n", tok);
    return 0;
}
