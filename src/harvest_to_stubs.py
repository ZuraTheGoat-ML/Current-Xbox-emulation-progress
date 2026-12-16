import os, re, subprocess, sys, tempfile

ROOT = r"D:\axiom-proof"
REPORT = os.path.join(ROOT, "out", "missing_imports_report.txt")
OUT_CPP = os.path.join(ROOT, "bridge", "auto_harvested_stubs.cpp")

KNOWN_TEMPLATES = {
    "XUserGetDefaultUser": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetDefaultUser(void** user) {\n'
        '    static uint64_t kDefXuid = 0x0009000087654321ULL;\n'
        '    if (user) *user = &kDefXuid;\n'
        '    return S_OK;\n'
        '}\n'
    ),
    "XUserGetGamertag": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XUserGetGamertag(void* user, size_t sz, char* gt, size_t* used) {\n'
        '    (void)user;\n'
        '    const char* tag = "AxiomPlayer1";\n'
        '    if (used) *used = 13;\n'
        '    if (!gt || sz < 13) return E_INVALIDARG;\n'
        '    memcpy(gt, tag, 13);\n'
        '    return S_OK;\n'
        '}\n'
    ),
    "XGameSaveWriteBlobLocal": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveWriteBlobLocal(const char* name, const void* data, size_t sz) {\n'
        '    (void)name; (void)data; (void)sz;\n'
        '    return S_OK;\n'
        '}\n'
    ),
    "XNetworkingGetConnectivityHint": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XNetworkingGetConnectivityHint(void* hint) {\n'
        '    if (!hint) return E_INVALIDARG;\n    memset(hint, 0, 16);\n    *(uint32_t*)hint = 1;\n    return S_OK;\n}\n'
    ),
    "XAudio2Create": (
        'extern "C" HRESULT __stdcall AxiomGdk_XAudio2Create(void**, uint32_t);\n'
        'extern "C" __declspec(dllexport) HRESULT __stdcall XAudio2Create(void** ppXAudio2, uint32_t flags, uint32_t proc) {\n'
        '    (void)proc;\n    return AxiomGdk_XAudio2Create(ppXAudio2, flags);\n}\n'
    ),
    "XSystemGetAppSpecificDeviceId": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XSystemGetAppSpecificDeviceId(size_t sz, char* buf, size_t* used) {\n'
        '    const char* id = "AXIOM-SERIESX-0001";\n    if (used) *used = 19;\n    if (!buf || sz < 19) return E_INVALIDARG;\n'
        '    memcpy(buf, id, 19);\n    return S_OK;\n}\n'
    ),
    "XUserAddAsync": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddAsync(uint32_t opt, void* asyncBlock) {\n'
        '    (void)opt; struct Ab { void* q; void* c; void (__stdcall *cb)(void*); }; Ab* a = (Ab*)asyncBlock; if (a && a->cb) a->cb(a);\n    return S_OK;\n}\n'
    ),
    "XUserAddResult": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XUserAddResult(void* asyncBlock, void** newUser) {\n'
        '    (void)asyncBlock;\n    static uint64_t kXuid = 0x0009000012345678ULL;\n    if (newUser) *newUser = &kXuid;\n    return S_OK;\n}\n'
    ),
    "XGameLicenseCheckAsync": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XGameLicenseCheckAsync(void* asyncBlock) {\n'
        '    (void)asyncBlock;\n    return S_OK;\n}\n'
    ),
    "XGameLicenseCheckResult": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XGameLicenseCheckResult(void* asyncBlock, bool* isValid) {\n'
        '    (void)asyncBlock;\n    if (isValid) *isValid = true;\n    return S_OK;\n}\n'
    ),
    "XGameSaveReadBlobData": (
        'extern "C" __declspec(dllexport) HRESULT __stdcall XGameSaveReadBlobData(void* cont, const char** names, uint32_t cnt, size_t sz, void* data) {\n'
        '    (void)cont; (void)names; (void)cnt; (void)sz;\n    if (data) memset(data, 0, sz);\n    return S_OK;\n}\n'
    ),
}

def make_stub(dll_name: str, sym: str, use_ai: bool) -> str:
    if sym in KNOWN_TEMPLATES:
        return f"// [TEMPLATE FROM {dll_name}]\n" + KNOWN_TEMPLATES[sym]
    if use_ai:
        prompt = f"Write a single C++ return statement (return S_OK; or return E_NOTIMPL;) for Xbox GDK function {sym}:\n"
        res = subprocess.run(["ollama", "run", "axiom:1.3b", prompt], capture_output=True, text=True, timeout=20)
        m = re.search(r"\breturn\s+(?:S_OK|E_NOTIMPL)\s*;", res.stdout)
        if m:
            return (
                f"// [AI-ASSISTED BY axiom:1.3b FROM {dll_name}]\n"
                f'extern "C" __declspec(dllexport) HRESULT __stdcall {sym}(void* a1, void* a2, void* a3, void* a4) {{\n'
                f'    (void)a1; (void)a2; (void)a3; (void)a4;\n'
                f'    {m.group(0)}\n'
                f'}}\n'
            )
    return (
        f"// [HARVESTED STUB FROM {dll_name}]\n"
        f'extern "C" __declspec(dllexport) HRESULT __stdcall {sym}(void* a1, void* a2, void* a3, void* a4) {{\n'
        f'    (void)a1; (void)a2; (void)a3; (void)a4;\n'
        f'    return E_NOTIMPL;\n'
        f'}}\n'
    )

def main() -> int:
    use_ai = "--ai" in sys.argv
    existing = open(OUT_CPP, "r", encoding="utf-8").read() if os.path.exists(OUT_CPP) else "#include <windows.h>\n#include <stdint.h>\n#include <string.h>\n\n"
    harvested = []
    if os.path.exists(REPORT):
        for line in open(REPORT, "r", encoding="utf-8"):
            if "!" in line.strip():
                dll, sym = line.strip().split("!", 1)
                if re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", sym):
                    harvested.append((dll, sym))
    for dll, sym in dict.fromkeys(harvested):
        if f" {sym}(" not in existing:
            existing += "\n" + make_stub(dll, sym, use_ai)
            print(f"[HARVEST-TO-STUBS] Added {dll}!{sym}")
    open(OUT_CPP, "w", encoding="utf-8").write(existing)
    return subprocess.run(["ninja", "-f", "ninja/build.ninja"], cwd=ROOT).returncode

if __name__ == "__main__":
    sys.exit(main())






