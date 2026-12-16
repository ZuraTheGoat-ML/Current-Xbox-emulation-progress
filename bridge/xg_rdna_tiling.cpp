#include "xg_rdna.h"
#include <string.h>

static uint32_t Part1By1_16(uint32_t n) {
    n &= 0x0000FFFFu;
    n = (n ^ (n << 8)) & 0x00FF00FFu;
    n = (n ^ (n << 4)) & 0x0F0F0F0Fu;
    n = (n ^ (n << 2)) & 0x33333333u;
    n = (n ^ (n << 1)) & 0x55555555u;
    return n;
}

// Computes intra-64KB macro-tile byte offset for 128x128 4-byte pixels (65,536 bytes per macro-tile)
static uint32_t ComputeRdna64KBOffset(uint32_t lx, uint32_t ly, uint32_t mode) {
    // 256B micro-block = 8x8 pixels (64 * 4B = 256B); 16x16 micro-blocks = 128x128 pixels (64KB)
    uint32_t microOffset = (Part1By1_16(lx & 7u) | (Part1By1_16(ly & 7u) << 1)) * 4u;
    uint32_t bx = (lx >> 3) & 15u;
    uint32_t by = (ly >> 3) & 15u;
    if (mode == AXIOM_XG_SWIZZLE_64KB_D_RGBA) {
        // RDNA Displayable XOR pipe/bank swizzle across upper macro-tile bits
        bx ^= ((by >> 1) & 3u) | ((by & 1u) << 2);
    }
    uint32_t blockIndex = (Part1By1_16(bx) | (Part1By1_16(by) << 1)) & 255u;
    return (blockIndex << 8) | microOffset;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_DeswizzleRdna64KB_RGBA8(
    const uint8_t* srcTiled, uint8_t* dstLinear, uint32_t width, uint32_t height, uint32_t dstRowPitch, uint32_t swizzleMode)
{
    if (!srcTiled || !dstLinear || width == 0 || height == 0 || dstRowPitch < width * 4u) return E_INVALIDARG;
    if (swizzleMode != AXIOM_XG_SWIZZLE_64KB_S_RGBA && swizzleMode != AXIOM_XG_SWIZZLE_64KB_D_RGBA) return E_INVALIDARG;

    uint32_t macroTilesX = (width + 127u) >> 7;
    for (uint32_t y = 0; y < height; ++y) {
        uint8_t* dstRow = dstLinear + (size_t)y * dstRowPitch;
        uint32_t mty = y >> 7;
        uint32_t ly  = y & 127u;
        for (uint32_t x = 0; x < width; ++x) {
            uint32_t mtx = x >> 7;
            uint32_t lx  = x & 127u;
            size_t macroBase = ((size_t)mty * macroTilesX + mtx) << 16; // * 65536
            size_t srcOff = macroBase + ComputeRdna64KBOffset(lx, ly, swizzleMode);
            memcpy(dstRow + (size_t)x * 4u, srcTiled + srcOff, 4);
        }
    }
    return S_OK;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_DecompressDccBlocks_RGBA8(
    const uint8_t* dccKeys, uint32_t blockCount, const uint8_t* compressedPayload, size_t payloadBytes, uint8_t* dstLinearBlocks)
{
    if (!dccKeys || blockCount == 0 || !dstLinearBlocks) return E_INVALIDARG;
    size_t srcCursor = 0;
    for (uint32_t b = 0; b < blockCount; ++b) {
        uint8_t key = dccKeys[b];
        uint8_t* dstBlock = dstLinearBlocks + (size_t)b * 256u;
        if (key == 0x00) {
            memset(dstBlock, 0, 256); // Fast clear (0,0,0,0)
        } else if (key == 0xFF) {
            if (!compressedPayload || srcCursor + 256u > payloadBytes) return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
            memcpy(dstBlock, compressedPayload + srcCursor, 256);
            srcCursor += 256u;
        } else if (key == 0x01) {
            if (!compressedPayload || srcCursor + 4u > payloadBytes) return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER);
            uint32_t solid = 0; memcpy(&solid, compressedPayload + srcCursor, 4);
            srcCursor += 4u;
            for (uint32_t p = 0; p < 64; ++p) memcpy(dstBlock + p * 4u, &solid, 4);
        } else {
            return E_NOTIMPL;
        }
    }
    return S_OK;
}
