#include "XGameSave.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile LONG g_CallbackCount = 0;
static void CALLBACK OnAsyncDone(XAsyncBlock*) { InterlockedIncrement(&g_CallbackCount); }

int main(void) {
    if (XTaskQueueCreate(XTaskQueueDispatchMode_Immediate, XTaskQueueDispatchMode_Manual, nullptr) != E_INVALIDARG) return 1;
    XTaskQueueHandle q = nullptr;
    if (FAILED(XTaskQueueCreate(XTaskQueueDispatchMode_Immediate, XTaskQueueDispatchMode_Manual, &q)) || !q) return 2;

    // 1. Initialize XGameSave provider with manual completion callback
    XAsyncBlock abInit = { q, nullptr, OnAsyncDone, {} };
    if (FAILED(XGameSaveInitializeProviderAsync(nullptr, "00000000-0000-0000-0000-000000000001", false, &abInit))) return 3;
    if (!XTaskQueueDispatch(q, XTaskQueuePort_Completion, 0) || g_CallbackCount != 1) return 4;
    XGameSaveProviderHandle prov = nullptr;
    if (FAILED(XGameSaveInitializeProviderResult(&abInit, &prov)) || !prov) return 5;

    // 2. Create save container & write persistent binary payload
    XGameSaveContainerHandle cont = nullptr;
    if (FAILED(XGameSaveCreateContainer(prov, "CampaignSlot0", &cont)) || !cont) return 6;
    XGameSaveUpdateHandle upd = nullptr;
    if (FAILED(XGameSaveCreateUpdate(cont, "Campaign Slot 0", &upd)) || !upd) return 7;

    const char* savePayload = "AXIOM_XBOX_SAVE_DATA_v1_LEVEL_04_HP_100";
    if (FAILED(XGameSaveSubmitBlobWrite(upd, "save_slot_0", (const uint8_t*)savePayload, strlen(savePayload) + 1))) return 8;
    XAsyncBlock abWrite = { q, nullptr, OnAsyncDone, {} };
    if (FAILED(XGameSaveSubmitUpdateAsync(upd, &abWrite))) return 9;
    if (!XTaskQueueDispatch(q, XTaskQueuePort_Completion, 0) || g_CallbackCount != 2) return 10;
    if (FAILED(XGameSaveSubmitUpdateResult(&abWrite))) return 11;
    XGameSaveCloseUpdate(upd);

    // 3. Read save blob back & verify byte-for-byte persistence
    const char* names[1] = { "save_slot_0" };
    XAsyncBlock abRead = { q, nullptr, OnAsyncDone, {} };
    if (FAILED(XGameSaveReadBlobDataAsync(cont, names, 1, &abRead))) return 12;
    if (!XTaskQueueDispatch(q, XTaskQueuePort_Completion, 0) || g_CallbackCount != 3) return 13;
    XGameSaveBlob blob = {};
    if (FAILED(XGameSaveReadBlobDataResult(&abRead, sizeof(blob), &blob)) || !blob.data) return 14;
    if (strcmp((const char*)blob.data, savePayload) != 0) return 15;

    free(blob.data);
    XGameSaveCloseContainer(cont);
    XGameSaveCloseProvider(prov);
    XTaskQueueCloseHandle(q);
    printf("[PHASE D XASYNC + XGAMESAVE GATE] Manual XTaskQueue dispatch (3 callbacks) + persistent save round-trip verified (rc=0)\n");
    return 0;
}
