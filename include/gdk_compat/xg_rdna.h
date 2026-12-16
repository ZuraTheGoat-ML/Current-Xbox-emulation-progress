#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - AMD RDNA Macro-Tile & DCC Decompression
// Reference: AMD RDNA2/RDNA3 ISA & Xbox Series X XG TileMode Specifications (SW_64KB_S / SW_64KB_D / DCC).
#include "gamecore.h"

enum AXIOM_XG_SWIZZLE_MODE {
    AXIOM_XG_SWIZZLE_LINEAR      = 0,
    AXIOM_XG_SWIZZLE_8X8_MORTON  = 1,
    AXIOM_XG_SWIZZLE_64KB_S_RGBA = 2, // RDNA 64KB Standard 2D (128x128x4B = 65,536B macro-tile)
    AXIOM_XG_SWIZZLE_64KB_D_RGBA = 3  // RDNA 64KB Displayable 2D (XOR bank/pipe swizzle)
};

// [COMPAT-BRIDGE] Deswizzles RDNA 64KB macro-tiled RGBA8 surfaces into linear row-major pitch memory.
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_DeswizzleRdna64KB_RGBA8(
    const uint8_t* srcTiled,
    uint8_t* dstLinear,
    uint32_t width,
    uint32_t height,
    uint32_t dstRowPitch,
    uint32_t swizzleMode
);

// [COMPAT-BRIDGE] Decodes AMD DCC (Delta Color Compression) 256-byte color blocks + 1B/block DCC keys.
// Key 0x00 = transparent black clear, Key 0xFF = uncompressed 256B block, Key 0x01 = solid base color (4B).
AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_DecompressDccBlocks_RGBA8(
    const uint8_t* dccKeys,
    uint32_t blockCount,
    const uint8_t* compressedPayload,
    size_t payloadBytes,
    uint8_t* dstLinearBlocks
);
