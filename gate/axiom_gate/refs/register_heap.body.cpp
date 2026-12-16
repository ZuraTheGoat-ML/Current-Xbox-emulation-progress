    if (!dev || !pcHeap || sizeBytes == 0) return E_INVALIDARG;
    if (baseAddr + sizeBytes < baseAddr) return E_INVALIDARG;
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        HeapMapping* m = &dev->heapTable[i];
        if (!m->active) continue;
        if (baseAddr < m->xboxBaseAddr + m->sizeBytes && m->xboxBaseAddr < baseAddr + sizeBytes)
            return HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS);
    }
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        HeapMapping* m = &dev->heapTable[i];
        if (!m->active) {
            m->xboxBaseAddr = baseAddr;
            m->sizeBytes = sizeBytes;
            m->pcD3D12Heap = pcHeap;
            m->active = true;
            return S_OK;
        }
    }
    return E_OUTOFMEMORY;
}
