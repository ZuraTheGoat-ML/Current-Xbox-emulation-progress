#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

extern "C" __declspec(dllimport) uint32_t __stdcall XG_ComputeXboxMicroTileOffset(uint32_t, uint32_t, uint32_t, uint32_t);
extern "C" __declspec(dllimport) HRESULT  __stdcall XG_DeswizzleTexture2D_RGBA8(const uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t);

int main() {
    const uint32_t W = 64, H = 64, PITCH = 256;
    uint8_t* xboxBuf = (uint8_t*)calloc(W * H, 4);
    uint8_t* pcBuf   = (uint8_t*)calloc(H, PITCH);

    // Encode ground-truth (x, y) coordinates into Xbox 8x8 Morton-swizzled memory
    for (uint32_t y = 0; y < H; ++y) {
        for (uint32_t x = 0; x < W; ++x) {
            uint32_t off = XG_ComputeXboxMicroTileOffset(x, y, W, 4);
            xboxBuf[off + 0] = (uint8_t)x;
            xboxBuf[off + 1] = (uint8_t)y;
            xboxBuf[off + 2] = (uint8_t)(x ^ y);
            xboxBuf[off + 3] = 0xFF;
        }
    }

    HRESULT hr = XG_DeswizzleTexture2D_RGBA8(xboxBuf, pcBuf, W, H, PITCH);
    uint32_t mismatches = 0;
    for (uint32_t y = 0; y < H; ++y) {
        for (uint32_t x = 0; x < W; ++x) {
            uint8_t* px = pcBuf + y * PITCH + x * 4;
            if (px[0] != (uint8_t)x || px[1] != (uint8_t)y || px[2] != (uint8_t)(x ^ y) || px[3] != 0xFF) ++mismatches;
        }
    }

    printf("[PHASE 4 GPU] XG_DeswizzleTexture2D_RGBA8 (64x64 8x8 Morton Tiles -> 256B Linear Pitch) HR=0x%08lX | PixelMismatches=%u/4096\n",
           hr, mismatches);
    free(xboxBuf); free(pcBuf);
    return 0;
}
