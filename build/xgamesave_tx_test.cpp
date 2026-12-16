#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveCreateContainer(void*, const char*, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveCreateUpdate(void*, const char*, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveSubmitBlobWrite(void*, const char*, const uint8_t*, size_t);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveSubmitUpdate(void*);
extern "C" __declspec(dllimport) void    __stdcall XGameSaveCloseUpdate(void*);
extern "C" __declspec(dllimport) void    __stdcall XGameSaveCloseContainer(void*);

int main() {
    void* container = nullptr;
    void* update = nullptr;

    HRESULT hr1 = XGameSaveCreateContainer(nullptr, "CampaignSlot0", &container);
    HRESULT hr2 = XGameSaveCreateUpdate(container, "Main Campaign", &update);

    const char* worldState = "CHAPTER=4|BOSS_DEFEATED=1|HP=100";
    const char* inventory  = "SWORD=KUSABIMARU|GOURDS=5";
    HRESULT hr3 = XGameSaveSubmitBlobWrite(update, "WorldState", (const uint8_t*)worldState, strlen(worldState));
    HRESULT hr4 = XGameSaveSubmitBlobWrite(update, "Inventory",  (const uint8_t*)inventory,  strlen(inventory));
    HRESULT hr5 = XGameSaveSubmitUpdate(update);

    printf("[1] Container HR=0x%08lX | Update HR=0x%08lX | StageBlobs HR=(0x%08lX, 0x%08lX) | Commit HR=0x%08lX\n",
           hr1, hr2, hr3, hr4, hr5);

    XGameSaveCloseUpdate(update);
    XGameSaveCloseContainer(container);
    return 0;
}
