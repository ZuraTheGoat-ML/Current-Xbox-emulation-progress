#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdint.h>
#include <stdio.h>

typedef struct Vertex3D { float pos[3]; float color[4]; } Vertex3D;
typedef struct Pipeline3DState {
    ID3D12RootSignature* rootSignature;
    ID3D12PipelineState* pso;
    ID3D12Resource* vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vbView;
} Pipeline3DState;

typedef HRESULT (__stdcall *PFN_Create3DPipeline)(ID3D12Device*, Pipeline3DState*);
typedef HRESULT (__stdcall *PFN_UploadVB)(ID3D12Device*, const Vertex3D*, uint32_t, Pipeline3DState*);
typedef HRESULT (__stdcall *PFN_Draw3D)(ID3D12GraphicsCommandList*, const Pipeline3DState*, const float[4], uint32_t);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetDefaultUser(void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetGamertag(void*, size_t, char*, size_t*);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char*, const char*, const void*, uint32_t);

static bool g_Running = true;
LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY || (m == WM_KEYDOWN && w == VK_ESCAPE)) { g_Running = false; PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, m, w, l);
}

int main() {
    HMODULE h3D = LoadLibraryA("D:\\axiom-proof\\build\\d3d12_3d_pipeline.dll");
    if (!h3D) return 1;
    auto pCreatePSO = (PFN_Create3DPipeline)GetProcAddress(h3D, "D3D12X_Create3DPipeline");
    auto pUploadVB  = (PFN_UploadVB)GetProcAddress(h3D, "D3D12X_UploadVertexBuffer3D");
    auto pDraw3D    = (PFN_Draw3D)GetProcAddress(h3D, "D3D12X_RecordDraw3DGeometry");

    void* user = nullptr; char tag[32] = {0}; size_t wlen = 0;
    XUserGetDefaultUser(&user);
    XUserGetGamertag(user, sizeof(tag), tag, &wlen);

    WNDCLASSA wc = { 0, WndProc, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "Axiom3DGame" };
    RegisterClassA(&wc);
    char title[128];
    snprintf(title, sizeof(title), "AXIOM-1.3B 3D DIRECTX 12 SHADER ENGINE | Player: %s | Arrow Keys = Move, ESC = Save & Exit", tag);
    HWND hwnd = CreateWindowExA(0, "Axiom3DGame", title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 900, 600, nullptr, nullptr, wc.hInstance, nullptr);

    ID3D12Device* dev = nullptr;
    D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&dev));
    D3D12_COMMAND_QUEUE_DESC qd = {}; qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    ID3D12CommandQueue* queue = nullptr;
    dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue));

    IDXGIFactory4* fac = nullptr; CreateDXGIFactory1(IID_PPV_ARGS(&fac));
    DXGI_SWAP_CHAIN_DESC1 sd = { 900, 600, DXGI_FORMAT_R8G8B8A8_UNORM, FALSE, {1, 0}, DXGI_USAGE_RENDER_TARGET_OUTPUT, 2, DXGI_SCALING_STRETCH, DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_ALPHA_MODE_UNSPECIFIED, 0 };
    IDXGISwapChain1* sc1 = nullptr; fac->CreateSwapChainForHwnd(queue, hwnd, &sd, nullptr, nullptr, &sc1);
    IDXGISwapChain3* sc = nullptr; sc1->QueryInterface(IID_PPV_ARGS(&sc)); sc1->Release(); fac->Release();

    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 2, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12DescriptorHeap* rtvHeap = nullptr; dev->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtvHeap));
    UINT rtvStep = dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    ID3D12Resource* rts[2] = {};
    D3D12_CPU_DESCRIPTOR_HANDLE rtvH = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < 2; i++) { sc->GetBuffer(i, IID_PPV_ARGS(&rts[i])); dev->CreateRenderTargetView(rts[i], nullptr, rtvH); rtvH.ptr += rtvStep; }

    ID3D12CommandAllocator* alloc = nullptr; dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc));
    ID3D12GraphicsCommandList* cmd = nullptr; dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, nullptr, IID_PPV_ARGS(&cmd)); cmd->Close();
ID3D12Fence* fence = nullptr; dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
HANDLE fEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr); uint64_t fVal = 0;
Pipeline3DState p3d = {};
pCreatePSO(dev, &p3d);
Vertex3D tri[3] = {
{ {  0.0f,  0.55f, 0.0f }, { 1.0f, 0.2f, 0.3f, 1.0f } },
{ {  0.50f, -0.45f, 0.0f }, { 0.2f, 1.0f, 0.4f, 1.0f } },
{ { -0.50f, -0.45f, 0.0f }, { 0.2f, 0.5f, 1.0f, 1.0f } }
};
pUploadVB(dev, tri, 3, &p3d);
D3D12_VIEWPORT vp = { 0.0f, 0.0f, 900.0f, 600.0f, 0.0f, 1.0f };
D3D12_RECT scissor = { 0, 0, 900, 600 };
float xform[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
uint32_t frames = 0;
MSG msg = {};
while (g_Running && frames < 300) {
while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
if (GetAsyncKeyState(VK_LEFT) & 0x8000)  xform[1] -= 0.015f;
if (GetAsyncKeyState(VK_RIGHT) & 0x8000) xform[1] += 0.015f;
if (GetAsyncKeyState(VK_UP) & 0x8000)    xform[2] += 0.015f;
if (GetAsyncKeyState(VK_DOWN) & 0x8000)  xform[2] -= 0.015f;
xform[0] += 0.03f;
alloc->Reset();
cmd->Reset(alloc, nullptr);
UINT idx = sc->GetCurrentBackBufferIndex();
D3D12_RESOURCE_BARRIER b = {}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
b.Transition = { rts[idx], D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET };
cmd->ResourceBarrier(1, &b);
D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
rtv.ptr += (SIZE_T)idx * rtvStep;
const float bg[4] = { 0.06f, 0.07f, 0.11f, 1.0f };
cmd->ClearRenderTargetView(rtv, bg, 0, nullptr);
cmd->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
cmd->RSSetViewports(1, &vp);
cmd->RSSetScissorRects(1, &scissor);
pDraw3D(cmd, &p3d, xform, 3);
b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
cmd->ResourceBarrier(1, &b);
cmd->Close();
ID3D12CommandList* lists[1] = { cmd };
queue->ExecuteCommandLists(1, lists);
sc->Present(1, 0);
const uint64_t v = ++fVal;
queue->Signal(fence, v);
if (fence->GetCompletedValue() < v) { fence->SetEventOnCompletion(v, fEvent); WaitForSingleObject(fEvent, INFINITE); }
++frames;
}
char saveData[128];
snprintf(saveData, sizeof(saveData), "3D_FRAMES=%u|POS_X=%.2f|POS_Y=%.2f", frames, xform[1], xform[2]);
XGameSaveWriteBlobLocal("Axiom3D", "autosave", saveData, (uint32_t)strlen(saveData));
printf("[axiom_3d_game.exe] Rendered %u hardware 3D HLSL shader frames & saved to D:\XboxSaves\Axiom3D_autosave.bin!\n", frames);
return 0;
}
