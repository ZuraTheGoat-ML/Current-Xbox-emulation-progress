#include "candidate.cpp"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main() {
    WrappedD3D12Device dev = {};
    FRAME_TOKEN t = 0, prev = 0;
    CHECK(D3D12X_WaitFrameEventX(nullptr, 100, &t) == E_INVALIDARG);
    CHECK(D3D12X_WaitFrameEventX(&dev, 100, nullptr) == E_INVALIDARG);
    CHECK(D3D12X_WaitFrameEventX(&dev, 100, &t) == E_FAIL);            // no waitable, no timer

    dev.fallbackTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    CHECK(dev.fallbackTimer != NULL);
    LARGE_INTEGER due; due.QuadPart = -160000LL;
    SetWaitableTimer(dev.fallbackTimer, &due, 16, NULL, NULL, FALSE);

    LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&a);
    for (int i = 0; i < 5; ++i) {
        CHECK(D3D12X_WaitFrameEventX(&dev, 100, &t) == S_OK);
        CHECK(t > prev); prev = t;
    }
    QueryPerformanceCounter(&b);
    double ms = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
    CHECK(ms > 55.0 && ms < 120.0);                                     // really paced by the timer
    CHECK(D3D12X_WaitFrameEventX(&dev, 0, &t) == HRESULT_FROM_WIN32(ERROR_TIMEOUT));
    CHECK(dev.currentFrameToken == (LONG64)prev);                       // timeout must NOT bump the token

    dev.frameWaitable = CreateEventA(NULL, FALSE, FALSE, NULL);         // preferred over timer, never signaled
    CHECK(D3D12X_WaitFrameEventX(&dev, 30, &t) == HRESULT_FROM_WIN32(ERROR_TIMEOUT));
    SetEvent(dev.frameWaitable);
    CHECK(D3D12X_WaitFrameEventX(&dev, 30, &t) == S_OK);
    printf("PASS (%.1f ms for 5 frames)\n", ms);
    return 0;
}
