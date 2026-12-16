#include "xaudio2_x.h"
#include <mmsystem.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef MMRESULT (WINAPI *PFN_waveOutOpen)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
typedef MMRESULT (WINAPI *PFN_waveOutPrepareHeader)(HWAVEOUT, LPWAVEHDR, UINT);
typedef MMRESULT (WINAPI *PFN_waveOutWrite)(HWAVEOUT, LPWAVEHDR, UINT);
typedef MMRESULT (WINAPI *PFN_waveOutUnprepareHeader)(HWAVEOUT, LPWAVEHDR, UINT);
typedef MMRESULT (WINAPI *PFN_waveOutClose)(HWAVEOUT);

static HWAVEOUT g_hWaveOut = NULL;
static WAVEHDR  g_WaveHdr  = {};
static int16_t* g_PcmBuf   = nullptr;

static void EnsureWaveOut(uint32_t sampleRate, uint32_t channels) {
    if (g_hWaveOut) return;
    HMODULE hMm = LoadLibraryA("winmm.dll");
    auto fnOpen = hMm ? (PFN_waveOutOpen)GetProcAddress(hMm, "waveOutOpen") : nullptr;
    if (!fnOpen) return;
    WAVEFORMATEX wfx = {};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = (WORD)channels;
    wfx.nSamplesPerSec = sampleRate;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = (WORD)(channels * 2);
    wfx.nAvgBytesPerSec = sampleRate * wfx.nBlockAlign;
    fnOpen(&g_hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL);
}

static void SubmitPcmBytes(const uint8_t* data, uint32_t bytes) {
    if (!g_hWaveOut || !data || bytes == 0) return;
    HMODULE hMm = GetModuleHandleA("winmm.dll");
    auto fnPrep = (PFN_waveOutPrepareHeader)GetProcAddress(hMm, "waveOutPrepareHeader");
    auto fnWrite = (PFN_waveOutWrite)GetProcAddress(hMm, "waveOutWrite");
    auto fnUnprep = (PFN_waveOutUnprepareHeader)GetProcAddress(hMm, "waveOutUnprepareHeader");
    if (g_WaveHdr.dwFlags & WHDR_PREPARED) fnUnprep(g_hWaveOut, &g_WaveHdr, sizeof(g_WaveHdr));
    free(g_PcmBuf);
    g_PcmBuf = (int16_t*)malloc(bytes);
    if (!g_PcmBuf) return;
    memcpy(g_PcmBuf, data, bytes);
    memset(&g_WaveHdr, 0, sizeof(g_WaveHdr));
    g_WaveHdr.lpData = (LPSTR)g_PcmBuf;
    g_WaveHdr.dwBufferLength = bytes;
    fnPrep(g_hWaveOut, &g_WaveHdr, sizeof(g_WaveHdr));
    fnWrite(g_hWaveOut, &g_WaveHdr, sizeof(g_WaveHdr));
}

class AxiomSourceVoice final : public IXAudio2SourceVoice {
public:
    uint32_t rate, ch;
    AxiomSourceVoice(uint32_t r, uint32_t c) : rate(r), ch(c) {}
    HRESULT STDMETHODCALLTYPE SubmitSourceBuffer(const XAUDIO2_BUFFER* b, const void*) override {
        if (!b || !b->pAudioData) return E_INVALIDARG;
        EnsureWaveOut(rate, ch);
        SubmitPcmBytes(b->pAudioData, b->AudioBytes);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Start(uint32_t, uint32_t) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Stop(uint32_t, uint32_t) override { return S_OK; }
    void    STDMETHODCALLTYPE DestroyVoice(void) override { delete this; }
};

class AxiomMasteringVoice final : public IXAudio2MasteringVoice {
public:
    void STDMETHODCALLTYPE DestroyVoice(void) override { delete this; }
};

class AxiomXAudio2 final : public IXAudio2 {
public:
    LONG ref;
    AxiomXAudio2() : ref(1) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID a, void** b) override { if (!b) return E_INVALIDARG; if (IsEqualIID(a, IID_IUnknown)) { *b = this; AddRef(); return S_OK; } return E_NOINTERFACE; }
    ULONG   STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&ref); }
    ULONG   STDMETHODCALLTYPE Release() override { ULONG r = InterlockedDecrement(&ref); if (!r) delete this; return r; }
    HRESULT STDMETHODCALLTYPE CreateMasteringVoice(IXAudio2MasteringVoice** pp, uint32_t ch, uint32_t sr) override {
        if (!pp) return E_INVALIDARG;
        EnsureWaveOut(sr, ch);
        *pp = new AxiomMasteringVoice();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE CreateSourceVoice(IXAudio2SourceVoice** pp, uint32_t sr, uint32_t ch) override {
        if (!pp) return E_INVALIDARG;
        *pp = new AxiomSourceVoice(sr, ch);
        return S_OK;
    }
};

HRESULT AXIOM_GDK_CALL AxiomGdk_XAudio2Create(IXAudio2** ppXAudio2, uint32_t) {
    if (!ppXAudio2) return E_INVALIDARG;
    *ppXAudio2 = new AxiomXAudio2();
    return S_OK;
}

static uint8_t* g_WavBuf = nullptr;
void AXIOM_GDK_CALL AxiomGdk_PlaySynthTone(float freqHz, uint32_t durationMs) {
    HMODULE hMm = LoadLibraryA("winmm.dll");
    typedef BOOL (WINAPI *PFN_PlaySoundA)(LPCSTR, HMODULE, DWORD);
    auto fnPlay = hMm ? (PFN_PlaySoundA)GetProcAddress(hMm, "PlaySoundA") : nullptr;
    const uint32_t sr = 44100, frames = (sr * durationMs) / 1000, dataBytes = frames * 4;
    if (!fnPlay || frames == 0) return;
    uint8_t* wav = (uint8_t*)malloc(44 + dataBytes);
    if (!wav) return;
    uint32_t riffSz = 36 + dataBytes, fmtSz = 16, byteRate = sr * 4;
    uint16_t pcmFmt = 1, ch = 2, align = 4, bits = 16;
    memcpy(wav + 0, "RIFF", 4); memcpy(wav + 4, &riffSz, 4); memcpy(wav + 8, "WAVEfmt ", 8);
    memcpy(wav + 16, &fmtSz, 4); memcpy(wav + 20, &pcmFmt, 2); memcpy(wav + 22, &ch, 2);
    memcpy(wav + 24, &sr, 4); memcpy(wav + 28, &byteRate, 4); memcpy(wav + 32, &align, 2);
    memcpy(wav + 34, &bits, 2); memcpy(wav + 36, "data", 4); memcpy(wav + 40, &dataBytes, 4);
    int16_t* dst = (int16_t*)(wav + 44);
    for (uint32_t i = 0; i < frames; ++i) {
        float env = 1.0f - ((float)i / (float)frames);
        int16_t v = (int16_t)(sinf(2.0f * 3.14159265f * freqHz * ((float)i / (float)sr)) * env * 14000.0f);
        dst[i * 2] = v; dst[i * 2 + 1] = v;
    }
    fnPlay(NULL, NULL, 0);
    free(g_WavBuf); g_WavBuf = wav;
    fnPlay((LPCSTR)g_WavBuf, NULL, 0x0004 | 0x0002 | 0x0001); // SND_MEMORY | SND_ASYNC
}

