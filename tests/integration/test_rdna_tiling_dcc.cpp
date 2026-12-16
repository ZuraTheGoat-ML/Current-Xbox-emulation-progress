#include "xg_rdna.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t Part1By1(uint32_t n) {
    n &= 0xFFFFu; n = (n ^ (n << 8)) & 0x00FF00FFu; n = (n ^ (n << 4)) & 0x0F0F0F0Fu;
    n = (n ^ (n << 2)) & 0x33333333u; n = (n ^ (n << 1)) & 0x55555555u; return n;
}

static size_t Encode64KB(uint32_t x, uint32_t y, uint32_t w, uint32_t mode) {
    uint32_t lx = x & 127u, ly = y & 127u;
    uint32_t micro = (Part1By1(lx & 7u) | (Part1By1(ly & 7u) << 1)) * 4u;
    uint32_t bx = (lx >> 3) & 15u, by = (ly >> 3) & 15u;
    if (mode == AXIOM_XG_SWIZZLE_64KB_D_RGBA) bx ^= ((by >> 1) & 3u) | ((by & 1u) << 2);
    uint32_t blk = (Part1By1(bx) | (Part1By1(by) << 1)) & 255u;
    return (((size_t)(y >> 7) * ((w + 127u) >> 7) + (x >> 7)) << 16) | (blk << 8) | micro;
}

int main(void) {
    // 1. Negative contract checks
    uint8_t dummy[16] = {};
    if (AxiomGdk_DeswizzleRdna64KB_RGBA8(nullptr, dummy, 128, 128, 512, AXIOM_XG_SWIZZLE_64KB_S_RGBA) != E_INVALIDARG) return 1;
    if (AxiomGdk_DeswizzleRdna64KB_RGBA8(dummy, dummy, 128, 128, 128, AXIOM_XG_SWIZZLE_64KB_S_RGBA) != E_INVALIDARG) return 2;
    if (AxiomGdk_DecompressDccBlocks_RGBA8(nullptr, 1, dummy, 16, dummy) != E_INVALIDARG) return 3;

    // 2. 256x256 (4 x 64KB macro-tiles = 262,144 bytes) SW_64KB_S & SW_64KB_D round-trip
    const uint32_t W = 256, H = 256, PITCH = W * 4;
    uint8_t* tiled = (uint8_t*)calloc(W * H, 4);
    uint8_t* lin   = (uint8_t*)calloc(H, PITCH);
    uint32_t modes[2] = { AXIOM_XG_SWIZZLE_64KB_S_RGBA, AXIOM_XG_SWIZZLE_64KB_D_RGBA };
    for (int m = 0; m < 2; ++m) {
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = 0; x < W; ++x) {
                uint32_t px = 0xFF000000u | ((x & 0xFFu) << 16) | ((y & 0xFFu) << 8) | ((x ^ y) & 0xFFu);
                memcpy(tiled + Encode64KB(x, y, W, modes[m]), &px, 4);
            }
        if (FAILED(AxiomGdk_DeswizzleRdna64KB_RGBA8(tiled, lin, W, H, PITCH, modes[m]))) return 4 + m;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = 0; x < W; ++x) {
                uint32_t exp = 0xFF000000u | ((x & 0xFFu) << 16) | ((y & 0xFFu) << 8) | ((x ^ y) & 0xFFu);
                uint32_t got = 0; memcpy(&got, lin + y * PITCH + x * 4, 4);
                if (got != exp) return 6 + m;
            }
    }

    // 3. 3-block DCC key decompression (0x00=clear, 0x01=solid 0xDEADBEEF, 0xFF=raw 256B)
    uint8_t keys[3] = { 0x00, 0x01, 0xFF };
    uint8_t payload[4 + 256] = {};
    uint32_t solid = 0xDEADBEEFu; memcpy(payload, &solid, 4);
    for (int i = 0; i < 256; ++i) payload[4 + i] = (uint8_t)i;
    uint8_t dccOut[3 * 256] = {};
    if (FAILED(AxiomGdk_DecompressDccBlocks_RGBA8(keys, 3, payload, sizeof(payload), dccOut))) return 8;
    for (int i = 0; i < 256; ++i) if (dccOut[i] != 0) return 9;
    uint32_t b1px = 0; memcpy(&b1px, dccOut + 256 + 60 * 4, 4);
    if (b1px != 0xDEADBEEFu || dccOut[512 + 255] != 255) return 10;

    free(tiled); free(lin);
    printf("[PHASE E1 RDNA + DCC GATE] 256x256 SW_64KB_S/D macro-tiles + DCC metadata blocks verified (rc=0)\n");
    return 0;
}
