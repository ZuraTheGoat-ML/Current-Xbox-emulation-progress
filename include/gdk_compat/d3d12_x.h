#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - Xbox One / GameCore D3D12 COM & Frame Pacing Header
// Reference: Microsoft Xbox-GDK-Samples (Samples/IntroGraphics/SimpleTriangle/DeviceResources.cpp)
#include <d3d12.h>
#include <dxgi1_4.h>
#include "gamecore.h"

typedef uint64_t D3D12XBOX_FRAME_PIPELINE_TOKEN;
#define D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL 0ULL

enum D3D12XBOX_FRAME_INTERVAL { D3D12XBOX_FRAME_INTERVAL_60_HZ = 16667 };
enum D3D12XBOX_FRAME_EVENT    { D3D12XBOX_FRAME_EVENT_ORIGIN = 0, D3D12XBOX_FRAME_EVENT_DISPLAY = 1 };
enum D3D12XBOX_WAIT_FRAME_EVENT_FLAGS     { D3D12XBOX_WAIT_FRAME_EVENT_FLAG_NONE = 0 };
enum D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAGS { D3D12XBOX_SCHEDULE_FRAME_EVENT_FLAG_NONE = 0 };
enum D3D12XBOX_FRAME_INTERVAL_FLAGS       { D3D12XBOX_FRAME_INTERVAL_FLAG_NONE = 0 };

struct D3D12XBOX_PRESENT_PLANE_PARAMETERS {
    D3D12XBOX_FRAME_PIPELINE_TOKEN Token;
    UINT ResourceCount;
    ID3D12Resource* const* ppResources;
    DXGI_COLOR_SPACE_TYPE ColorSpace;
    RECT SourceRect;
    RECT DestRect;
};

struct D3D12XBOX_PRESENT_PARAMETERS { UINT Flags; };

// [COMPAT-BRIDGE-COM] COM vtable extensions inheriting from ID3D12CommandQueue / ID3D12Device.
// Preserves all desktop D3D12 vtable slots (0..18 on Queue, 0..43 on Device) and appends Xbox methods
// so C++ callers can invoke queue->PresentX(...) and dev->WaitFrameEventX(...) natively.
struct IAxiomD3D12CommandQueueX : public ID3D12CommandQueue {
    virtual HRESULT STDMETHODCALLTYPE PresentX(UINT planeCount, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* planes, const D3D12XBOX_PRESENT_PARAMETERS* params) = 0;
    virtual HRESULT STDMETHODCALLTYPE SuspendX(UINT flags) = 0;
    virtual HRESULT STDMETHODCALLTYPE ResumeX(void) = 0;
};

struct IAxiomD3D12DeviceX : public ID3D12Device {
    virtual HRESULT STDMETHODCALLTYPE SetFrameIntervalX(IDXGIOutput* output, UINT intervalUs, UINT period, UINT flags) = 0;
    virtual HRESULT STDMETHODCALLTYPE ScheduleFrameEventX(UINT eventType, UINT64 offsetUs, void* ctx, UINT flags) = 0;
    virtual HRESULT STDMETHODCALLTYPE WaitFrameEventX(UINT eventType, UINT timeoutMs, void* ctx, UINT flags, D3D12XBOX_FRAME_PIPELINE_TOKEN* outToken) = 0;
};

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_SetFrameIntervalX(ID3D12Device* dev, IDXGIOutput* output, UINT intervalUs, UINT period, UINT flags);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_ScheduleFrameEventX(ID3D12Device* dev, UINT eventType, UINT64 offsetUs, void* ctx, UINT flags);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_WaitFrameEventX(ID3D12Device* dev, UINT eventType, UINT timeoutMs, void* ctx, UINT flags, D3D12XBOX_FRAME_PIPELINE_TOKEN* outToken);
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_PresentX(ID3D12CommandQueue* queue, UINT planeCount, const D3D12XBOX_PRESENT_PLANE_PARAMETERS* planes, const D3D12XBOX_PRESENT_PARAMETERS* params);
