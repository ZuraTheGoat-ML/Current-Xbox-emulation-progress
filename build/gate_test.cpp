#include "candidate.cpp"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main() {
    WrappedD3D12Device dev = {};
    dev.fallbackTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    CHECK(dev.fallbackTimer != NULL);
    LARGE_INTEGER due; due.QuadPart = -160000LL;
    SetWaitableTimer(dev.fallbackTimer, &due, 16, NULL, NULL, FALSE);
    CHECK(D3D12X_WaitFrameEventX(nullptr, 100, nullptr) == E_INVALIDARG);
    LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    FRAME_TOKEN prev = 0, t = 0;
    for (int i = 0; i < 5; ++i) {
        CHECK(D3D12X_WaitFrameEventX(&dev, 100, &t) == S_OK);
        CHECK(t > prev); prev = t;
    }
    QueryPerformanceCounter(&b);
    double ms = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
    CHECK(ms > 60.0 && ms < 110.0);
    CHECK(D3D12X_WaitFrameEventX(&dev, 0, &t) == HRESULT_FROM_WIN32(ERROR_TIMEOUT));
    printf("PASS (%.1f ms for 5 frames)\n", ms);
    return 0;
}