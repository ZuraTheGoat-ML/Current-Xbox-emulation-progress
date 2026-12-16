#include "xbox_vfs.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    // 1. Parse Microsoft's authentic Xbox GDK MicrosoftGameConfig.mgc from SimpleTexture
    AXIOM_GAME_CONFIG cfg = {};
    if (FAILED(AxiomGdk_ParseGameConfig("D:\\axiom-proof\\samples\\Xbox-GDK-Samples\\Samples\\IntroGraphics\\SimpleTexture\\MicrosoftGameConfig.mgc", &cfg))) return 1;
    if (cfg.titleId[0] == '\0' || cfg.executableName[0] == '\0') return 2;

    // 2. Mount Xbox D:\ package root & verify virtual D:\ and T:\ file redirection
    if (FAILED(AxiomGdk_MountGameRoot(L"D:\\axiom-proof\\samples\\Xbox-GDK-Samples\\Samples\\IntroGraphics\\SimpleTexture"))) return 3;

    HANDLE hShader = AxiomGdk_CreateFileW(L"D:\\PixelShader.hlsl", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hShader == INVALID_HANDLE_VALUE) return 4;
    DWORD sz = GetFileSize(hShader, NULL);
    CloseHandle(hShader);
    if (sz == 0 || sz == INVALID_FILE_SIZE) return 5;

    HANDLE hScratch = AxiomGdk_CreateFileW(L"T:\\pipeline_cache.bin", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hScratch == INVALID_HANDLE_VALUE) return 6;
    DWORD bw = 0; WriteFile(hScratch, "PSO1", 4, &bw, NULL);
    CloseHandle(hScratch);
    if (bw != 4) return 7;

    printf("[PHASE F1 XBOX VFS GATE] Parsed TitleId=%s Exe=%s | D:\\PixelShader.hlsl (%lu B) + T:\\ scratch verified (rc=0)\n",
           cfg.titleId, cfg.executableName, sz);
    return 0;
}
