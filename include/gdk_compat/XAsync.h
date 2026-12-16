#pragma once
#include "gamecore.h"

typedef struct XTaskQueueObject* XTaskQueueHandle;
enum XTaskQueueDispatchMode { XTaskQueueDispatchMode_Immediate = 0, XTaskQueueDispatchMode_ThreadPool = 1, XTaskQueueDispatchMode_SerializedThreadPool = 2, XTaskQueueDispatchMode_Manual = 3 };
enum XTaskQueuePort { XTaskQueuePort_Work = 0, XTaskQueuePort_Completion = 1 };

struct XAsyncBlock;
typedef void (CALLBACK *XAsyncCompletionRoutine)(struct XAsyncBlock* asyncBlock);
typedef void (CALLBACK *XTaskQueueCallback)(void* context, bool canceled);

struct XAsyncBlock {
    XTaskQueueHandle queue;
    void* context;
    XAsyncCompletionRoutine callback;
    unsigned char internal[sizeof(void*) * 4];
};

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XTaskQueueCreate(XTaskQueueDispatchMode workMode, XTaskQueueDispatchMode completionMode, XTaskQueueHandle* queue);
AXIOM_GDK_API void    AXIOM_GDK_CALL XTaskQueueCloseHandle(XTaskQueueHandle queue);
AXIOM_GDK_API bool    AXIOM_GDK_CALL XTaskQueueDispatch(XTaskQueueHandle queue, XTaskQueuePort port, uint32_t timeoutInMs);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XTaskQueueSubmitCallback(XTaskQueueHandle queue, XTaskQueuePort port, void* callbackContext, XTaskQueueCallback callback);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XTaskQueueSubmitDelayedCallback(XTaskQueueHandle queue, XTaskQueuePort port, uint32_t delayMs, void* callbackContext, XTaskQueueCallback callback);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XAsyncGetStatus(XAsyncBlock* asyncBlock, bool wait);
