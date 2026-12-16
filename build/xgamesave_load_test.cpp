#include <windows.h>
#include <stdint.h>
#include <stdio.h>

typedef struct XGameSaveBlobInfo { char name[128]; uint32_t size; } XGameSaveBlobInfo;
typedef struct XGameSaveBlob { XGameSaveBlobInfo info; uint8_t* data; } XGameSaveBlob;
typedef bool (__stdcall *XGameSaveBlobInfoCallback)(const XGameSaveBlobInfo*, void*);

extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveCreateContainer(void*, const char*, void**);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveEnumerateBlobInfo(void*, void*, XGameSaveBlobInfoCallback);
extern "C" __declspec(dllimport) HRESULT __stdcall XGameSaveReadBlobData(void*, const char**, uint32_t*, size_t, XGameSaveBlob*);
extern "C" __declspec(dllimport) void    __stdcall XGameSaveCloseContainer(void*);

static bool __stdcall OnEnumBlob(const XGameSaveBlobInfo* info, void* ctx) {
    printf("  [Enum] Found Blob: \"%s\" (%u bytes)\n", info->name, info->size);
    (*(uint32_t*)ctx)++;
    return true;
}

int main() {
    void* container = nullptr;
    XGameSaveCreateContainer(nullptr, "CampaignSlot0", &container);

    uint32_t foundCount = 0;
    HRESULT hr1 = XGameSaveEnumerateBlobInfo(container, &foundCount, OnEnumBlob);
    printf("[1] XGameSaveEnumerateBlobInfo HR=0x%08lX | TotalBlobs=%u\n", hr1, foundCount);

    const char* names[2] = { "WorldState", "Inventory" };
    uint32_t count = 2;
    uint8_t storage[2048] = {};
    HRESULT hr2 = XGameSaveReadBlobData(container, names, &count, sizeof(storage), (XGameSaveBlob*)storage);
    XGameSaveBlob* blobs = (XGameSaveBlob*)storage;
    printf("[2] XGameSaveReadBlobData HR=0x%08lX | Loaded=%u -> [%s]=\"%.*s\" | [%s]=\"%.*s\"\n",
           hr2, count,
           blobs[0].info.name, blobs[0].info.size, (char*)blobs[0].data,
           blobs[1].info.name, blobs[1].info.size, (char*)blobs[1].data);

    XGameSaveCloseContainer(container);
    return 0;
}
