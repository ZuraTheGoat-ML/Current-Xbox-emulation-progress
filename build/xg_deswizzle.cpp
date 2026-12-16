#include <windows.h>
#include <dxgiformat.h>
#include <stdint.h>
#include <string.h>

static inline uint32_t Part1By1(uint32_t n) {
    n &= 0x0000FFFF;
    n = (n ^ (n << 8)) & 0x00FF00FF;
    n = (n ^ (n << 4)) & 0x0F0F0F0F;
    n = (n ^ (n << 2)) & 0x33333333;
    n = (n ^ (n << 1)) & 0x55555555;
    return n;
}

extern "C" __declspec(dllexport) uint32_t __stdcall XG_ComputeXboxMicroTileOffset(uint32_t elemX, uint32_t elemY, uint32_t widthInElems, uint32_t bytesPerElem) {
    uint32_t tilesPerRow = (widthInElems + 7) / 8;
    uint32_t tileX = elemX / 8, tileY = elemY / 8;
    uint32_t localX = elemX & 7, localY = elemY & 7;
    uint32_t macroIndex = (tileY * tilesPerRow + tileX) * 64;
    uint32_t mortonLocal = (Part1By1(localY) << 1) | Part1By1(localX);
    return (macroIndex + mortonLocal) * bytesPerElem;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XG_DeswizzleTexture2D_RGBA8(const uint8_t* src, uint8_t* dst, uint32_t w, uint32_t h, uint32_t pitch) {
    if (!src || !dst || !w || !h || pitch < w * 4) return E_INVALIDARG;
    for (uint32_t y = 0; y < h; ++y) {
        uint8_t* row = dst + (size_t)y * pitch;
        for (uint32_t x = 0; x < w; ++x) memcpy(row + x * 4, src + XG_ComputeXboxMicroTileOffset(x, y, w, 4), 4);
    }
    return S_OK;
}

extern "C" __declspec(dllexport) HRESULT __stdcall XG_DeswizzleTexture2D_BCn(
    const uint8_t* xboxSwizzledSrc,
    uint8_t* pcLinearDst,
    uint32_t widthInTexels,
    uint32_t heightInTexels,
    uint32_t bytesPerBlock,
    uint32_t pcRowPitch
) {
    if (!xboxSwizzledSrc || !pcLinearDst || (bytesPerBlock != 8 && bytesPerBlock != 16)) return E_INVALIDARG;
    uint32_t blocksW = (widthInTexels + 3) / 4;
    uint32_t blocksH = (heightInTexels + 3) / 4;
    if (pcRowPitch < blocksW * bytesPerBlock) return E_INVALIDARG;

    for (uint32_t by = 0; by < blocksH; ++by) {
        uint8_t* dstRow = pcLinearDst + (size_t)by * pcRowPitch;
        for (uint32_t bx = 0; bx < blocksW; ++bx) {
            uint32_t srcOff = XG_ComputeXboxMicroTileOffset(bx, by, blocksW, bytesPerBlock);
            memcpy(dstRow + (size_t)bx * bytesPerBlock, xboxSwizzledSrc + srcOff, bytesPerBlock);
        }
    }
    return S_OK;
}
