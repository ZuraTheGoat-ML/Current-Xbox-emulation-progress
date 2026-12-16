#include "winrt_x.h"
#include <wchar.h>

typedef HRESULT (WINAPI *PFN_RoGetActivationFactory)(HSTRING, REFIID, void**);
typedef PCWSTR  (WINAPI *PFN_WindowsGetStringRawBuffer)(HSTRING, UINT32*);

HRESULT AXIOM_GDK_CALL AxiomGdk_RoGetActivationFactory(HSTRING activatableClassId, REFIID iid, void** factory) {
    if (!factory) return E_INVALIDARG;
    *factory = nullptr;
    HMODULE hCombase = LoadLibraryA("combase.dll");
    if (!hCombase) return E_FAIL;

    auto fnRaw = (PFN_WindowsGetStringRawBuffer)GetProcAddress(hCombase, "WindowsGetStringRawBuffer");
    auto fnAct = (PFN_RoGetActivationFactory)GetProcAddress(hCombase, "RoGetActivationFactory");
    if (fnRaw && activatableClassId) {
        UINT32 len = 0;
        PCWSTR cls = fnRaw(activatableClassId, &len);
        // Intercept Xbox-exclusive Windows.Xbox.* namespaces cleanly instead of throwing REGDB_E_CLASSNOTREG
        if (cls && wcsncmp(cls, L"Windows.Xbox.", 13) == 0) {
            return E_NOINTERFACE;
        }
    }
    return fnAct ? fnAct(activatableClassId, iid, factory) : E_NOTIMPL;
}
