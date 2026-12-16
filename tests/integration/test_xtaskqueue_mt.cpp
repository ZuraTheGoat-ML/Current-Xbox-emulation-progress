#include "XAsync.h"
#include <stdio.h>

static volatile LONG g_DoneCount = 0;
static HANDLE g_AllDoneEvent = NULL;

static void CALLBACK OnPoolWork(void* ctx, bool canceled) {
    if (!canceled && ctx) InterlockedIncrement((volatile LONG*)ctx);
    if (InterlockedIncrement(&g_DoneCount) == 16 && g_AllDoneEvent) SetEvent(g_AllDoneEvent);
}

int main(void) {
    if (XTaskQueueSubmitCallback(nullptr, XTaskQueuePort_Work, nullptr, nullptr) != E_INVALIDARG) return 1;
    XTaskQueueHandle q = nullptr;
    if (FAILED(XTaskQueueCreate(XTaskQueueDispatchMode_ThreadPool, XTaskQueueDispatchMode_ThreadPool, &q)) || !q) return 2;

    g_AllDoneEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    volatile LONG sum = 0;
    for (int i = 0; i < 16; ++i) {
        HRESULT hr = (i == 15)
            ? XTaskQueueSubmitDelayedCallback(q, XTaskQueuePort_Work, 15, (void*)&sum, OnPoolWork)
            : XTaskQueueSubmitCallback(q, XTaskQueuePort_Work, (void*)&sum, OnPoolWork);
        if (FAILED(hr)) return 3;
    }

    if (WaitForSingleObject(g_AllDoneEvent, 3000) != WAIT_OBJECT_0 || sum != 16) return 4;
    CloseHandle(g_AllDoneEvent);
    XTaskQueueCloseHandle(q);
    printf("[PHASE G1 MULTITHREADED XTASKQUEUE GATE] 16 concurrent ThreadPool + delayed callbacks executed on OS worker threads (rc=0)\n");
    return 0;
}
