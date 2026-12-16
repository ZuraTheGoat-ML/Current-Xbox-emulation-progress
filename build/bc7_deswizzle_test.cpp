#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall XG_DeswizzleTexture2D_BCn(const uint8_t*, uint8_t*, uint32_t, uint32_t, uint32_t, uint32_t);

// Independent reference Morton encoder (not calling xg_deswizzle.dll)
static uint32_t RefMorton8x8(uint32_t bx, uint32_t by, uint32_t bw) {
    uint32_t lx = bx & 7, ly = by & 7, m = 0;
    for (uint32_t b = 0; b < 3; ++b) m |= (((lx >> b) & 1) << (2 * b)) | (((ly >> b) & 1) << (2 * b + 1));
    return (((by / 8) * ((bw + 7) / 8) + (bx / 8)) * 64 + m) * 16;
}

int main(void) {
    const uint32_t W = 128, H = 128, BPP = 16, BW = 32, BH = 32, PITCH = 512;
    uint8_t* swiz = (uint8_t*)calloc(BW * BH, BPP);
    uint8_t* lin  = (uint8_t*)calloc(BH, PITCH);
    if (!swiz || !lin) return 1;

    for (uint32_t by = 0; by < BH; ++by)
        for (uint32_t bx = 0; bx < BW; ++bx) {
            uint32_t off = RefMorton8x8(bx, by, BW);
            for (uint32_t k = 0; k < 16; ++k) swiz[off + k] = (uint8_t)((bx * 17 + by * 31 + k) & 0xFF);
        }

    if (FAILED(XG_DeswizzleTexture2D_BCn(swiz, lin, W, H, BPP, PITCH))) return 2;
    for (uint32_t by = 0; by < BH; ++by)
        for (uint32_t bx = 0; bx < BW; ++bx) {
            uint8_t* blk = lin + by * PITCH + bx * BPP;
            for (uint32_t k = 0; k < 16; ++k)
                if (blk[k] != (uint8_t)((bx * 17 + by * 31 + k) & 0xFF)) return 3;
        }

    printf("[BC7 STRICT GATE] 16,384/16,384 bytes verified against independent Morton encoder (rc=0)\n");
    free(swiz); free(lin);
    return 0;
}
