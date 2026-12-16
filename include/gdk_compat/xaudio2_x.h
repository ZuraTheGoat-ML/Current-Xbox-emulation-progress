#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - XAudio2 Procedural Audio Layer
#include "gamecore.h"
#include <unknwn.h>

struct XAUDIO2_BUFFER {
    uint32_t Flags;
    uint32_t AudioBytes;
    const uint8_t* pAudioData;
    uint32_t PlayBegin;
    uint32_t PlayLength;
    uint32_t LoopBegin;
    uint32_t LoopLength;
    uint32_t LoopCount;
    void* pContext;
};

struct IXAudio2SourceVoice {
    virtual HRESULT STDMETHODCALLTYPE SubmitSourceBuffer(const XAUDIO2_BUFFER* pBuffer, const void* pBufferWMA = nullptr) = 0;
    virtual HRESULT STDMETHODCALLTYPE Start(uint32_t Flags = 0, uint32_t OperationSet = 0) = 0;
    virtual HRESULT STDMETHODCALLTYPE Stop(uint32_t Flags = 0, uint32_t OperationSet = 0) = 0;
    virtual void    STDMETHODCALLTYPE DestroyVoice(void) = 0;
};

struct IXAudio2MasteringVoice {
    virtual void STDMETHODCALLTYPE DestroyVoice(void) = 0;
};

struct IXAudio2 : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE CreateMasteringVoice(IXAudio2MasteringVoice** ppMasteringVoice, uint32_t InputChannels = 2, uint32_t InputSampleRate = 44100) = 0;
    virtual HRESULT STDMETHODCALLTYPE CreateSourceVoice(IXAudio2SourceVoice** ppSourceVoice, uint32_t SampleRate = 44100, uint32_t Channels = 1) = 0;
};

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_XAudio2Create(IXAudio2** ppXAudio2, uint32_t Flags = 0);
AXIOM_GDK_API void    AXIOM_GDK_CALL AxiomGdk_PlaySynthTone(float freqHz, uint32_t durationMs);

