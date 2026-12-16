#include <windows.h>
#include <stdint.h>
#include <stdlib.h>

typedef void* HSTRING;
typedef const wchar_t* (__stdcall *PFN_WinGetStringRawBuffer)(HSTRING, UINT32*);

struct IGamepadStatics_Proxy;
typedef struct IGamepadStatics_Vtbl {
    HRESULT (__stdcall *QI)(IGamepadStatics_Proxy*, REFIID, void**);
    ULONG   (__stdcall *AddRef)(IGamepadStatics_Proxy*);
    ULONG   (__stdcall *Release)(IGamepadStatics_Proxy*);
    HRESULT (__stdcall *GetIids)(IGamepadStatics_Proxy*, ULONG*, IID**);
    HRESULT (__stdcall *GetRuntimeClassName)(IGamepadStatics_Proxy*, HSTRING*);
    HRESULT (__stdcall *GetTrustLevel)(IGamepadStatics_Proxy*, int*);
    HRESULT (__stdcall *add_GamepadAdded)(IGamepadStatics_Proxy*, void*, int64_t*);
    HRESULT (__stdcall *remove_GamepadAdded)(IGamepadStatics_Proxy*, int64_t);
    HRESULT (__stdcall *add_GamepadRemoved)(IGamepadStatics_Proxy*, void*, int64_t*);
    HRESULT (__stdcall *remove_GamepadRemoved)(IGamepadStatics_Proxy*, int64_t);
    HRESULT (__stdcall *get_Gamepads)(IGamepadStatics_Proxy*, void** outVectorView);
} IGamepadStatics_Vtbl;

struct IGamepadStatics_Proxy { IGamepadStatics_Vtbl* lpVtbl; volatile LONG refCount; };

static HRESULT __stdcall GP_QI(IGamepadStatics_Proxy* s, REFIID, void** ppv) { if (!ppv) return E_INVALIDARG; *ppv = s; s->refCount++; return S_OK; }
static ULONG   __stdcall GP_AddRef(IGamepadStatics_Proxy* s) { return InterlockedIncrement(&s->refCount); }
static ULONG   __stdcall GP_Release(IGamepadStatics_Proxy* s) { ULONG r = InterlockedDecrement(&s->refCount); if (!r) free(s); return r; }
static HRESULT __stdcall GP_StubOk(IGamepadStatics_Proxy*, void*, int64_t* tok) { if (tok) *tok = 1; return S_OK; }
static HRESULT __stdcall GP_RemOk(IGamepadStatics_Proxy*, int64_t) { return S_OK; }
static HRESULT __stdcall GP_GetGamepads(IGamepadStatics_Proxy* s, void** outVec) { if (!outVec) return E_INVALIDARG; *outVec = s; return S_OK; }

static IGamepadStatics_Vtbl g_GpVtbl = { GP_QI, GP_AddRef, GP_Release, nullptr, nullptr, nullptr, GP_StubOk, GP_RemOk, GP_StubOk, GP_RemOk, GP_GetGamepads };

extern "C" __declspec(dllexport) HRESULT __stdcall RoGetActivationFactory_Hook(HSTRING classId, REFIID riid, void** factory) {
    if (!factory) return E_INVALIDARG;
    auto* gp = (IGamepadStatics_Proxy*)calloc(1, sizeof(IGamepadStatics_Proxy));
    if (!gp) return E_OUTOFMEMORY;
    gp->lpVtbl = &g_GpVtbl; gp->refCount = 1;
    *factory = gp;
    return S_OK;
}
