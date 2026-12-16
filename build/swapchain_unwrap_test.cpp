#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>

int main() {
    WNDCLASSA wc = { 0, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "AxiomSwapTest" };
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(0, "AxiomSwapTest", "AXIOM SwapChain Unwrap Test", WS_OVERLAPPEDWINDOW, 0, 0, 320, 240, nullptr, nullptr, wc.hInstance, nullptr);

    ID3D12Device* dev = nullptr; D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT };
    ID3D12CommandQueue* q = nullptr; dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&q));

    IDXGIFactory4* fac = nullptr; CreateDXGIFactory2(0, IID_PPV_ARGS(&fac));
    DXGI_SWAP_CHAIN_DESC1 sd = { 320, 240, DXGI_FORMAT_R8G8B8A8_UNORM, FALSE, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 2, DXGI_SCALING_STRETCH, DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_ALPHA_MODE_UNSPECIFIED, 0 };
    IDXGISwapChain1* sc1 = nullptr;
    HRESULT hSc = fac->CreateSwapChainForHwnd(q, hwnd, &sd, nullptr, nullptr, &sc1); // Unwraps AxiomCommandQueue* -> r!
    HRESULT hPres = sc1 ? sc1->Present(0, 0) : E_FAIL;

    printf("[PHASE 4 SWAPCHAIN] AxiomDXGIFactory::CreateSwapChainForHwnd HR=0x%08lX | Live Present HR=0x%08lX\n", hSc, hPres);
    return 0;
}
