#include <windows.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) uint32_t __stdcall XSystemGetDeviceType(void);
extern "C" __declspec(dllimport) HRESULT  __stdcall XblAchievementsGetAchievementAsync(void);
extern "C" __declspec(dllimport) HRESULT  __stdcall D3D12X_SetFramePipelineToken(void);

int main() {
    printf("[unseen_aaa_probe.exe] ConsoleType = %u\n", XSystemGetDeviceType());
    printf("[unseen_aaa_probe.exe] XblAchievementsGetAchievementAsync HR = 0x%08lX\n", XblAchievementsGetAchievementAsync());
    printf("[unseen_aaa_probe.exe] D3D12X_SetFramePipelineToken HR = 0x%08lX\n", D3D12X_SetFramePipelineToken());
    return 0;
}
