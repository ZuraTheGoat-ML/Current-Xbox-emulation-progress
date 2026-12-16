#include "XGameRuntimeInit.h"
#include "d3d12_xs.h"
#include <stdio.h>

int main(void) {
    if (FAILED(XGameRuntimeInitialize())) return 1;
    ID3D12Device* dev = nullptr;
    if (FAILED(D3D12XboxCreateDevice(nullptr, nullptr, IID_PPV_ARGS(&dev))) || !dev) return 2;

    // 1. Negative contract checks
    D3D12XBOX_FRAME_PIPELINE_TOKEN tok = 999;
    if (AxiomGdk_SetFrameIntervalX(nullptr, nullptr, 16667, 1, 0) != E_INVALIDARG) return 3;
    if (AxiomGdk_SetFrameIntervalX(dev, nullptr, 0, 1, 0) != E_INVALIDARG) return 4;
    if (AxiomGdk_ScheduleFrameEventX(nullptr, D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0) != E_INVALIDARG) return 5;
    if (AxiomGdk_WaitFrameEventX(nullptr, D3D12XBOX_FRAME_EVENT_ORIGIN, 100, nullptr, 0, &tok) != E_INVALIDARG) return 6;
    if (AxiomGdk_WaitFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 100, nullptr, 0, nullptr) != E_INVALIDARG) return 7;
    if (AxiomGdk_PresentX(nullptr, 0, nullptr, nullptr) != E_INVALIDARG) return 8;
    if (AxiomGdk_PresentX((ID3D12CommandQueue*)0x1, 1, nullptr, nullptr) != E_INVALIDARG) return 9;

    // 2. Timeout contract check (100ms interval with 1ms wait timeout -> ERROR_TIMEOUT)
    if (FAILED(AxiomGdk_SetFrameIntervalX(dev, nullptr, 100000, 1, 0))) return 10;
    if (FAILED(AxiomGdk_ScheduleFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 100000, nullptr, 0))) return 11;
    HRESULT hrTo = AxiomGdk_WaitFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 1, nullptr, 0, &tok);
    if (hrTo != HRESULT_FROM_WIN32(ERROR_TIMEOUT) || tok != D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL) return 12;

    // 3. Positive 5-frame 60Hz (16,667 us) high-res timer pacing loop (~83.3 ms expected)
    if (FAILED(AxiomGdk_SetFrameIntervalX(dev, nullptr, D3D12XBOX_FRAME_INTERVAL_60_HZ, 1, 0))) return 13;
    LARGE_INTEGER freq, t0, t1;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    D3D12XBOX_FRAME_PIPELINE_TOKEN prevTok = 0;
    for (int f = 0; f < 5; ++f) {
        if (FAILED(AxiomGdk_ScheduleFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 0, nullptr, 0))) return 14;
        if (FAILED(AxiomGdk_WaitFrameEventX(dev, D3D12XBOX_FRAME_EVENT_ORIGIN, 1000, nullptr, 0, &tok))) return 15;
        if (tok <= prevTok) return 16;
        prevTok = tok;
    }
    QueryPerformanceCounter(&t1);
    double elapsedMs = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart;
    if (elapsedMs < 65.0 || elapsedMs > 140.0) return 17;

    dev->Release();
    XGameRuntimeUninitialize();
    printf("[FRAME PACING GATE] 5 frames @ 60Hz paced in %.2f ms (lastToken=%llu, rc=0)\n", elapsedMs, prevTok);
    return 0;
}
