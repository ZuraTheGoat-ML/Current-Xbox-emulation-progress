#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - Xbox One / GameCore D3D12 Header Boundary
// Isolates Xbox extension declarations from desktop <d3d12.h> and <dxgi1_4.h> without inventing unverified structs or vtables.
#include <d3d12.h>
#include <dxgi1_4.h>
#include "gamecore.h"

// Opaque forward declarations pending authoritative GDK ABI verification:
typedef uint64_t D3D12XBOX_FRAME_PIPELINE_TOKEN;
#define D3D12XBOX_FRAME_PIPELINE_TOKEN_NULL 0ULL
struct D3D12XBOX_PRESENT_PLANE_PARAMETERS;
struct D3D12XBOX_PRESENT_PARAMETERS;
