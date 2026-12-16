#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef HRESULT (__stdcall *PFN_SysXA2)(void**, uint32_t, uint32_t);
struct IXAudio2_Proxy;
struct IXAudio2Voice_Proxy;

typedef struct IXAudio2Voice_Vtbl { void* pad[18]; void (__stdcall *DestroyVoice)(IXAudio2Voice_Proxy*); } IXAudio2Voice_Vtbl;
struct IXAudio2Voice_Proxy { IXAudio2Voice_Vtbl* lpVtbl; uint32_t channels, sampleRate; };

typedef struct IXAudio2_Vtbl {
    HRESULT (__stdcall *QI)(IXAudio2_Proxy*, REFIID, void**);
    ULONG   (__stdcall *AddRef)(IXAudio2_Proxy*);
    ULONG   (__stdcall *Release)(IXAudio2_Proxy*);
    HRESULT (__stdcall *Reg)(IXAudio2_Proxy*, void*);
    void    (__stdcall *Unreg)(IXAudio2_Proxy*, void*);
    HRESULT (__stdcall *CreateSourceVoice)(IXAudio2_Proxy*, IXAudio2Voice_Proxy**, const WAVEFORMATEX*, uint32_t, float, void*, const void*, const void*);
    HRESULT (__stdcall *CreateSubmixVoice)(IXAudio2_Proxy*, IXAudio2Voice_Proxy**, uint32_t, uint32_t, uint32_t, uint32_t, const void*, const void*);
    HRESULT (__stdcall *CreateMasteringVoice)(IXAudio2_Proxy*, IXAudio2Voice_Proxy**, uint32_t, uint32_t, uint32_t, LPCWSTR, const void*, uint32_t);
    HRESULT (__stdcall *StartEngine)(IXAudio2_Proxy*);
    void    (__stdcall *StopEngine)(IXAudio2_Proxy*);
    HRESULT (__stdcall *Commit)(IXAudio2_Proxy*, uint32_t);
    void    (__stdcall *GetPerf)(IXAudio2_Proxy*, void*);
    void    (__stdcall *SetDebug)(IXAudio2_Proxy*, const void*, void*);
} IXAudio2_Vtbl;

struct IXAudio2_Proxy { IXAudio2_Vtbl* lpVtbl; IUnknown* realXA2; volatile LONG refCount; bool running; };

static void __stdcall Voice_Destroy(IXAudio2Voice_Proxy* s) { if (s) free(s); }
static IXAudio2Voice_Vtbl g_VoiceVtbl = { {}, Voice_Destroy };

static HRESULT __stdcall XA2_QI(IXAudio2_Proxy* s, REFIID, void** ppv) { if (!ppv) return E_INVALIDARG; *ppv = s; s->refCount++; return S_OK; }
static ULONG   __stdcall XA2_AddRef(IXAudio2_Proxy* s) { return InterlockedIncrement(&s->refCount); }
static ULONG   __stdcall XA2_Release(IXAudio2_Proxy* s) { ULONG r = InterlockedDecrement(&s->refCount); if (!r) { if (s->realXA2) s->realXA2->Release(); free(s); } return r; }
static HRESULT __stdcall XA2_Reg(IXAudio2_Proxy*, void*) { return S_OK; }
static void    __stdcall XA2_Unreg(IXAudio2_Proxy*, void*) {}
static HRESULT __stdcall XA2_Start(IXAudio2_Proxy* s) { if (!s) return E_INVALIDARG; s->running = true; return S_OK; }
static void    __stdcall XA2_Stop(IXAudio2_Proxy* s) { if (s) s->running = false; }
static HRESULT __stdcall XA2_Commit(IXAudio2_Proxy*, uint32_t) { return S_OK; }
static void    __stdcall XA2_Perf(IXAudio2_Proxy*, void* p) { if (p) memset(p, 0, 64); }
static void    __stdcall XA2_Debug(IXAudio2_Proxy*, const void*, void*) {}

static HRESULT __stdcall XA2_MakeVoice(IXAudio2_Proxy* s, IXAudio2Voice_Proxy** ppv, uint32_t ch, uint32_t rate) {
    if (!s || !ppv) return E_INVALIDARG;
    auto* v = (IXAudio2Voice_Proxy*)calloc(1, sizeof(IXAudio2Voice_Proxy));
    if (!v) return E_OUTOFMEMORY;
    v->lpVtbl = &g_VoiceVtbl; v->channels = ch ? ch : 2; v->sampleRate = rate ? rate : 48000;
    *ppv = v; return S_OK;
}
static HRESULT __stdcall XA2_Src(IXAudio2_Proxy* s, IXAudio2Voice_Proxy** ppv, const WAVEFORMATEX* w, uint32_t, float, void*, const void*, const void*) { return XA2_MakeVoice(s, ppv, w ? w->nChannels : 2, w ? w->nSamplesPerSec : 48000); }
static HRESULT __stdcall XA2_Sub(IXAudio2_Proxy* s, IXAudio2Voice_Proxy** ppv, uint32_t c, uint32_t r, uint32_t, uint32_t, const void*, const void*) { return XA2_MakeVoice(s, ppv, c, r); }
static HRESULT __stdcall XA2_Master(IXAudio2_Proxy* s, IXAudio2Voice_Proxy** ppv, uint32_t c, uint32_t r, uint32_t, LPCWSTR, const void*, uint32_t) { return XA2_MakeVoice(s, ppv, c, r); }

static IXAudio2_Vtbl g_XA2Vtbl = { XA2_QI, XA2_AddRef, XA2_Release, XA2_Reg, XA2_Unreg, XA2_Src, XA2_Sub, XA2_Master, XA2_Start, XA2_Stop, XA2_Commit, XA2_Perf, XA2_Debug };

extern "C" __declspec(dllexport) HRESULT __stdcall XAudio2Create(IXAudio2_Proxy** ppXA2, uint32_t flags, uint32_t proc) {
    if (!ppXA2) return E_INVALIDARG;
    auto* p = (IXAudio2_Proxy*)calloc(1, sizeof(IXAudio2_Proxy));
    if (!p) return E_OUTOFMEMORY;
    p->lpVtbl = &g_XA2Vtbl; p->refCount = 1; p->running = true;
    char sys[MAX_PATH]; GetSystemDirectoryA(sys, MAX_PATH); strcat_s(sys, "\\xaudio2_9.dll");
    if (HMODULE h = LoadLibraryA(sys)) { if (auto fn = (PFN_SysXA2)GetProcAddress(h, "XAudio2Create")) fn((void**)&p->realXA2, flags, proc); }
    *ppXA2 = p; return S_OK;
}
