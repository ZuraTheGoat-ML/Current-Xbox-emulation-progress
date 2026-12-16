    if (!dev || !outNewToken) return E_INVALIDARG;
    HANDLE h = dev->frameWaitable ? dev->frameWaitable : dev->fallbackTimer;
    if (!h) return E_FAIL;
    DWORD r = WaitForSingleObject(h, timeoutMs);
    if (r == WAIT_TIMEOUT) return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
    if (r != WAIT_OBJECT_0) return E_FAIL;
    LONG64 t = InterlockedIncrement64(&dev->currentFrameToken);
    *outNewToken = (FRAME_TOKEN)t;
    return S_OK;
}
