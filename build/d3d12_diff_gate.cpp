#include <windows.h>
#include <d3d12.h>
#include <stdint.h>
#include <stdio.h>

typedef HRESULT (__stdcall *PFN_D3D12Create)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);

int main(void) {
    char sys[MAX_PATH]; GetSystemDirectoryA(sys, MAX_PATH); strcat_s(sys, "\\d3d12.dll");
    auto fnRaw = (PFN_D3D12Create)GetProcAddress(LoadLibraryA(sys), "D3D12CreateDevice");
    ID3D12Device* rawDev = nullptr;
    if (FAILED(fnRaw(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&rawDev)))) return 1;

    D3D12_HEAP_DESC taintedHd = { 65536, { D3D12_HEAP_TYPE_DEFAULT }, 0, (D3D12_HEAP_FLAGS)(0x80000000 | D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS) };
    ID3D12Heap* rawHeap = nullptr;
    HRESULT rawHr = rawDev->CreateHeap(&taintedHd, IID_PPV_ARGS(&rawHeap));
    if (SUCCEEDED(rawHr)) return 2; // Must fail on raw PC d3d12.dll!

    ID3D12Device* axiomDev = nullptr;
    if (FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&axiomDev)))) return 3;

    // Verify QueryInterface retains the AxiomDevice proxy instead of leaking rawDev!
    ID3D12Device* qiDev = nullptr;
    if (FAILED(axiomDev->QueryInterface(IID_PPV_ARGS(&qiDev))) || qiDev != axiomDev) return 4;

    ID3D12Heap* cleanHeap = nullptr;
    HRESULT axiomHr = qiDev->CreateHeap(&taintedHd, IID_PPV_ARGS(&cleanHeap));
    if (FAILED(axiomHr) || !cleanHeap) return 5;

    printf("[DIFF D3D12 GATE] RawHost_TaintedHeap=0x%08lX (Rejected) | QI_ProxyRetained=%d | Axiom_TaintedHeap=0x%08lX (Sanitized, rc=0)\n",
           rawHr, (qiDev == axiomDev), axiomHr);
    return 0;
}
