#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>

typedef HRESULT (__stdcall *PFN_D3D12Create)(IUnknown*, D3D_FEATURE_LEVEL, REFIID, void**);
typedef HRESULT (__stdcall *PFN_DXGI2)(UINT, REFIID, void**);
typedef HRESULT (__stdcall *PFN_RoFactory)(void*, REFIID, void**);

int main() {
    HMODULE hD3D = LoadLibraryA("D:\\axiom-proof\\build\\d3d12_x.dll");
    HMODULE hWinRT = LoadLibraryA("D:\\axiom-proof\\build\\winrt_input_bridge.dll");
    auto fnDev = (PFN_D3D12Create)GetProcAddress(hD3D, "D3D12CreateDevice");
    auto fnFac = (PFN_DXGI2)GetProcAddress(hD3D, "CreateDXGIFactory2");
    auto fnRo  = (PFN_RoFactory)GetProcAddress(hWinRT, "RoGetActivationFactory_Hook");

    ID3D12Device* dev = nullptr; IDXGIFactory4* fac = nullptr; void* gp = nullptr;
    HRESULT h1 = fnDev(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    HRESULT h2 = fnFac(0, IID_PPV_ARGS(&fac));
    HRESULT h3 = fnRo(nullptr, IID_IUnknown, &gp);

    printf("[PHASE 3 ENTRY] D3D12CreateDevice=0x%08lX (AxiomDevice=%p) | CreateDXGIFactory2=0x%08lX | WinRT Gamepad=0x%08lX (%p)\n",
           h1, dev, h2, h3, gp);
    return 0;
}
