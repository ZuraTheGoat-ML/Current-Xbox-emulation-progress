#include <windows.h>
#include <stdint.h>
#include <stdio.h>

extern "C" __declspec(dllimport) HRESULT __stdcall GameInputCreate(void**);

int main(void) {
    void* gi = nullptr;
    if (GameInputCreate(nullptr) != E_INVALIDARG) return 1;
    if (FAILED(GameInputCreate(&gi)) || !gi) return 2;

    void** giVtbl = *(void***)gi;
    auto fnGetReading = (HRESULT (__stdcall *)(void*, uint32_t, void*, void**))giVtbl[3];
    void* rd = nullptr;
    if (FAILED(fnGetReading(gi, 0x00000008, nullptr, &rd)) || !rd) return 3;

    void** rdVtbl = *(void***)rd;
    uint32_t kind = ((uint32_t (__stdcall *)(void*))rdVtbl[3])(rd);
    uint64_t seq  = ((uint64_t (__stdcall *)(void*, uint32_t))rdVtbl[4])(rd, 0x00000008);
    uint8_t state[32] = {};
    bool ok = ((bool (__stdcall *)(void*, void*))rdVtbl[11])(rd, state); // Slot 11: GetGamepadState

    if (kind != 0x00000008 || seq != 1 || !ok) return 4;
    ((ULONG (__stdcall *)(void*))rdVtbl[2])(rd);
    ((ULONG (__stdcall *)(void*))giVtbl[2])(gi);
    printf("[GAMEINPUT ABI GATE] Slot3 Kind=0x%X | Slot4 Seq=%llu | Slot11 GetGamepadState=%d (rc=0)\n", kind, seq, ok);
    return 0;
}
