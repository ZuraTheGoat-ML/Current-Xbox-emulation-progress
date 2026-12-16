#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct GameInputGamepadState {
    uint32_t buttons;
    float leftTrigger, rightTrigger, leftThumbstickX, leftThumbstickY, rightThumbstickX, rightThumbstickY;
} GameInputGamepadState;

struct IGameInputReading_Proxy;
struct IGameInput_Proxy;

typedef struct IGameInputReading_Vtbl {
    HRESULT  (__stdcall *QueryInterface)(IGameInputReading_Proxy*, REFIID, void**);
    ULONG    (__stdcall *AddRef)(IGameInputReading_Proxy*);
    ULONG    (__stdcall *Release)(IGameInputReading_Proxy*);
    uint32_t (__stdcall *GetInputKind)(IGameInputReading_Proxy*);
    uint64_t (__stdcall *GetSequenceNumber)(IGameInputReading_Proxy*, uint32_t);
    uint64_t (__stdcall *GetTimestamp)(IGameInputReading_Proxy*);
    void     (__stdcall *GetDevice)(IGameInputReading_Proxy*, void**);
    bool     (__stdcall *GetRawReport)(IGameInputReading_Proxy*, void**);
    uint32_t (__stdcall *GetControllerAxisCount)(IGameInputReading_Proxy*);
    uint32_t (__stdcall *GetControllerAxisState)(IGameInputReading_Proxy*, uint32_t, float*);
    uint32_t (__stdcall *GetControllerButtonCount)(IGameInputReading_Proxy*);
    bool     (__stdcall *GetGamepadState)(IGameInputReading_Proxy*, GameInputGamepadState*);
} IGameInputReading_Vtbl;

struct IGameInputReading_Proxy { IGameInputReading_Vtbl* lpVtbl; volatile LONG refCount; uint64_t seq; uint64_t ts; };

typedef struct IGameInput_Vtbl {
    HRESULT  (__stdcall *QueryInterface)(IGameInput_Proxy*, REFIID, void**);
    ULONG    (__stdcall *AddRef)(IGameInput_Proxy*);
    ULONG    (__stdcall *Release)(IGameInput_Proxy*);
    HRESULT  (__stdcall *GetCurrentReading)(IGameInput_Proxy*, uint32_t, void*, IGameInputReading_Proxy**);
} IGameInput_Vtbl;

struct IGameInput_Proxy { IGameInput_Vtbl* lpVtbl; volatile LONG refCount; uint64_t seqCounter; };

static HRESULT  __stdcall Rd_QI(IGameInputReading_Proxy* s, REFIID, void** ppv) { if (!ppv) return E_INVALIDARG; *ppv = s; s->refCount++; return S_OK; }
static ULONG    __stdcall Rd_AddRef(IGameInputReading_Proxy* s) { return InterlockedIncrement(&s->refCount); }
static ULONG    __stdcall Rd_Release(IGameInputReading_Proxy* s) { ULONG r = InterlockedDecrement(&s->refCount); if (!r) free(s); return r; }
static uint32_t __stdcall Rd_Kind(IGameInputReading_Proxy*) { return 0x00000008; } // GameInputKindGamepad
static uint64_t __stdcall Rd_Seq(IGameInputReading_Proxy* s, uint32_t) { return s ? s->seq : 0; }
static uint64_t __stdcall Rd_Ts(IGameInputReading_Proxy* s) { return s ? s->ts : 0; }
static void     __stdcall Rd_Dev(IGameInputReading_Proxy*, void** d) { if (d) *d = nullptr; }
static bool     __stdcall Rd_Raw(IGameInputReading_Proxy*, void** r) { if (r) *r = nullptr; return false; }
static uint32_t __stdcall Rd_AxisCnt(IGameInputReading_Proxy*) { return 6; }
static uint32_t __stdcall Rd_AxisState(IGameInputReading_Proxy*, uint32_t, float*) { return 0; }
static uint32_t __stdcall Rd_BtnCnt(IGameInputReading_Proxy*) { return 14; }
static bool     __stdcall Rd_Gamepad(IGameInputReading_Proxy* s, GameInputGamepadState* out) {
    if (!s || !out) return false;
    memset(out, 0, sizeof(*out));
    if (GetAsyncKeyState(VK_SPACE) & 0x8000) out->buttons |= 0x0010; // GameInputGamepadA
    if (GetAsyncKeyState(VK_LEFT)  & 0x8000) out->leftThumbstickX = -1.0f;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) out->leftThumbstickX =  1.0f;
    return true;
}
static IGameInputReading_Vtbl g_RdVtbl = { Rd_QI, Rd_AddRef, Rd_Release, Rd_Kind, Rd_Seq, Rd_Ts, Rd_Dev, Rd_Raw, Rd_AxisCnt, Rd_AxisState, Rd_BtnCnt, Rd_Gamepad };

static HRESULT __stdcall GI_QI(IGameInput_Proxy* s, REFIID, void** ppv) { if (!ppv) return E_INVALIDARG; *ppv = s; s->refCount++; return S_OK; }
static ULONG   __stdcall GI_AddRef(IGameInput_Proxy* s) { return InterlockedIncrement(&s->refCount); }
static ULONG   __stdcall GI_Release(IGameInput_Proxy* s) { ULONG r = InterlockedDecrement(&s->refCount); if (!r) free(s); return r; }
static HRESULT __stdcall GI_GetCurrentReading(IGameInput_Proxy* s, uint32_t kind, void*, IGameInputReading_Proxy** outRd) {
    if (!s || !outRd) return E_INVALIDARG;
    if ((kind & 0x00000008) == 0) return E_FAIL;
    auto* rd = (IGameInputReading_Proxy*)calloc(1, sizeof(IGameInputReading_Proxy));
    if (!rd) return E_OUTOFMEMORY;
    rd->lpVtbl = &g_RdVtbl; rd->refCount = 1; rd->seq = ++s->seqCounter; rd->ts = GetTickCount64() * 1000ULL;
    *outRd = rd; return S_OK;
}
static IGameInput_Vtbl g_GiVtbl = { GI_QI, GI_AddRef, GI_Release, GI_GetCurrentReading };

extern "C" __declspec(dllexport) HRESULT __stdcall GameInputCreate(IGameInput_Proxy** outGI) {
    if (!outGI) return E_INVALIDARG;
    auto* gi = (IGameInput_Proxy*)calloc(1, sizeof(IGameInput_Proxy));
    if (!gi) return E_OUTOFMEMORY;
    gi->lpVtbl = &g_GiVtbl; gi->refCount = 1; *outGI = gi; return S_OK;
}
