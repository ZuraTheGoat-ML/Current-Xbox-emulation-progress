    if (!dev || !outPcHeap || !outHeapOffset) return E_INVALIDARG;
    for (int i = 0; i < MAX_MAPPED_HEAPS; ++i) {
        HeapMapping* m = &dev->heapTable[i];
        if (!m->active) continue;
        if (xboxAddr >= m->xboxBaseAddr && (xboxAddr - m->xboxBaseAddr) < m->sizeBytes) {
            *outPcHeap = m->pcD3D12Heap;
            *outHeapOffset = xboxAddr - m->xboxBaseAddr;
            return S_OK;
        }
    }
    return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
}
