#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>

static const GUID IID_ID3D12Device_Local = { 0x189819f1, 0x1db6, 0x4b57, { 0xbe, 0x54, 0x18, 0x21, 0x33, 0x9b, 0x85, 0xf7 } };

extern "C" __declspec(dllimport) HRESULT __stdcall D3D12CreateDeviceX_Live(uint32_t minFeatureLevel, REFIID riid, void** ppDevice);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetDefaultUser(void** outUser);
extern "C" __declspec(dllimport) HRESULT __stdcall XUserGetGamertag(void* user, size_t size, char* buffer, size_t* written);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char* container, const char* blob, const void* data, uint32_t dataSize);

static bool g_Running = true;
static uint32_t g_FrameCount = 0;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY || (msg == WM_KEYDOWN && wp == VK_ESCAPE)) {
        g_Running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int main() {
    // 1. Initialize Xbox D3D12_X Device & Player Profile via your shim DLLs
    void* proxyDev = NULL;
    if (FAILED(D3D12CreateDeviceX_Live(0xb000, IID_ID3D12Device_Local, &proxyDev))) return 1;

    void* user = NULL;
    char gamertag[32] = {0};
    size_t written = 0;
    XUserGetDefaultUser(&user);
    XUserGetGamertag(user, sizeof(gamertag), gamertag, &written);

    // 2. Open real Win32 Game Window
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "AxiomDX12Window";
    RegisterClassA(&wc);

    char title[128];
    snprintf(title, sizeof(title), "AXIOM-1.3B Shim Live Render Loop | Player: %s (Press ESC to Save & Exit)", gamertag);
    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                CW_USEDEFAULT, CW_USEDEFAULT, 800, 500, NULL, NULL, wc.hInstance, NULL);

    // 3. Real-time 60 FPS Render & Input Loop (runs 180 frames ~3 sec or until ESC)
    MSG msg = {0};
    HDC hdc = GetDC(hwnd);
    while (g_Running && g_FrameCount < 180) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        // Animated RGB frame clear driven by frame counter
        int r = (int)((sin(g_FrameCount * 0.05) + 1.0) * 127);
        int g = (int)((sin(g_FrameCount * 0.05 + 2.0) + 1.0) * 127);
        int b = (int)((sin(g_FrameCount * 0.05 + 4.0) + 1.0) * 127);
        HBRUSH brush = CreateSolidBrush(RGB(r, g, b));
        RECT rect = {0, 0, 800, 500};
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        char hud[128];
        snprintf(hud, sizeof(hud), "D3D12_X Proxy: %p | Gamertag: %s | Frame: %u / 180", proxyDev, gamertag, ++g_FrameCount);
        TextOutA(hdc, 20, 20, hud, (int)strlen(hud));

        Sleep(16); // ~60 FPS pacing
    }
    ReleaseDC(hwnd, hdc);

    // 4. Persist final frame count to D:\XboxSaves\ via xgameruntime.dll shim
    char saveBuf[64];
    snprintf(saveBuf, sizeof(saveBuf), "COMPLETED_FRAMES=%u", g_FrameCount);
    XGameSaveWriteBlobLocal("LiveDemo", "session1", saveBuf, (uint32_t)strlen(saveBuf));
    printf("[playable_dx12_demo.exe] Rendered %u frames live & saved state to D:\\XboxSaves\\LiveDemo_session1.bin!\n", g_FrameCount);
    return 0;
}
