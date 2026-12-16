#include <windows.h>
#include <stdint.h>
#include <stdio.h>

struct IXAudio2Voice; struct IXAudio2;
typedef struct IXAudio2Voice_Vtbl { void* pad[18]; void (__stdcall *DestroyVoice)(IXAudio2Voice*); } IXAudio2Voice_Vtbl;
struct IXAudio2Voice { IXAudio2Voice_Vtbl* lpVtbl; uint32_t channels, sampleRate; };
typedef struct IXAudio2_Vtbl {
    HRESULT (__stdcall *QI)(IXAudio2*, REFIID, void**); ULONG (__stdcall *AddRef)(IXAudio2*); ULONG (__stdcall *Release)(IXAudio2*);
    HRESULT (__stdcall *Reg)(IXAudio2*, void*); void (__stdcall *Unreg)(IXAudio2*, void*);
    HRESULT (__stdcall *CreateSourceVoice)(IXAudio2*, IXAudio2Voice**, const WAVEFORMATEX*, uint32_t, float, void*, const void*, const void*);
    HRESULT (__stdcall *CreateSubmixVoice)(IXAudio2*, IXAudio2Voice**, uint32_t, uint32_t, uint32_t, uint32_t, const void*, const void*);
    HRESULT (__stdcall *CreateMasteringVoice)(IXAudio2*, IXAudio2Voice**, uint32_t, uint32_t, uint32_t, LPCWSTR, const void*, uint32_t);
    HRESULT (__stdcall *StartEngine)(IXAudio2*); void (__stdcall *StopEngine)(IXAudio2*); HRESULT (__stdcall *Commit)(IXAudio2*, uint32_t);
} IXAudio2_Vtbl;
struct IXAudio2 { IXAudio2_Vtbl* lpVtbl; IUnknown* realXA2; };
extern "C" __declspec(dllimport) HRESULT __stdcall XAudio2Create(IXAudio2**, uint32_t, uint32_t);

int main() {
    IXAudio2* xa2 = nullptr; IXAudio2Voice* master = nullptr; IXAudio2Voice* src = nullptr;
    WAVEFORMATEX wfx = { WAVE_FORMAT_PCM, 2, 48000, 192000, 4, 16, 0 };
    HRESULT h1 = XAudio2Create(&xa2, 0, 0);
    HRESULT h2 = xa2->lpVtbl->CreateMasteringVoice(xa2, &master, 2, 48000, 0, nullptr, nullptr, 0);
    HRESULT h3 = xa2->lpVtbl->CreateSourceVoice(xa2, &src, &wfx, 0, 2.0f, nullptr, nullptr, nullptr);
    HRESULT h4 = xa2->lpVtbl->StartEngine(xa2);
    printf("[1] XAudio2Create HR=0x%08lX (Sys=%p) | Master HR=0x%08lX (%uch@%uHz) | Source HR=0x%08lX | Start HR=0x%08lX\n",
           h1, xa2->realXA2, h2, master->channels, master->sampleRate, h3, h4);
    src->lpVtbl->DestroyVoice(src); master->lpVtbl->DestroyVoice(master); xa2->lpVtbl->Release(xa2);
    return 0;
}
