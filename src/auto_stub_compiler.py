import struct, json, subprocess, urllib.request
from pathlib import Path

OLLAMA_URL = "http://localhost:11434/api/generate"

def rva_to_offset(sections, rva):
    for v_size, v_addr, r_size, r_ptr in sections:
        if v_addr <= rva < v_addr + max(v_size, r_size):
            return r_ptr + (rva - v_addr)
    return None

def read_cstring(data, offset):
    end = data.find(b"\x00", offset)
    return data[offset:end].decode("ascii", errors="replace") if end != -1 else ""

def get_pe_sections(data):
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    num_sec = struct.unpack_from("<H", data, e_lfanew + 6)[0]
    opt_size = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt_off = e_lfanew + 24
    sec_off = opt_off + opt_size
    sections = []
    for i in range(num_sec):
        s = sec_off + i * 40
        sections.append(struct.unpack_from("<IIII", data, s + 8))
    return e_lfanew, opt_off, sections

def parse_pe_exports(dll_path: str) -> set[str]:
    data = Path(dll_path).read_bytes()
    e_lfanew, opt_off, sections = get_pe_sections(data)
    magic = struct.unpack_from("<H", data, opt_off)[0]
    dd_off = opt_off + (112 if magic == 0x20B else 96)
    exp_rva, exp_size = struct.unpack_from("<II", data, dd_off)
    if exp_rva == 0:
        return set()
    exp_off = rva_to_offset(sections, exp_rva)
    num_names = struct.unpack_from("<I", data, exp_off + 24)[0]
    names_rva = struct.unpack_from("<I", data, exp_off + 32)[0]
    names_off = rva_to_offset(sections, names_rva)
    exports = set()
    for i in range(num_names):
        name_rva = struct.unpack_from("<I", data, names_off + i * 4)[0]
        exports.add(read_cstring(data, rva_to_offset(sections, name_rva)))
    return exports

def synthesize_stub(dll_name: str, func_name: str) -> str:
    prompt = (
        f"#include <windows.h>\n#include <stdio.h>\n\n"
        f"// Auto-stub for {dll_name}!{func_name}\n"
        f"// Step 1: Log call via OutputDebugStringA\n"
        f"// Step 2: Return S_OK\n"
        f"extern \"C\" __declspec(dllexport) HRESULT __stdcall {func_name}(void) {{\n"
    )
    payload = json.dumps({
        "model": "axiom:1.3b",
        "prompt": prompt,
        "raw": True,
        "stream": False,
        "options": {"temperature": 0.1, "num_predict": 96, "stop": ["<｜end▁of▁sentence｜>", "\nextern \"C\"", "\n// "]}
    }).encode("utf-8")
    req = urllib.request.Request(OLLAMA_URL, data=payload, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as resp:
        body = json.loads(resp.read().decode("utf-8"))["response"].rstrip()
    return f"extern \"C\" __declspec(dllexport) HRESULT __stdcall {func_name}(void) {{\n{body}\n"

def auto_patch_dll(base_cpp: str, current_dll: str, demanded_symbols: list[str], out_cpp: str, out_dll: str):
    existing = parse_pe_exports(current_dll)
    missing = [s for s in demanded_symbols if s not in existing]
    print(f"Existing DLL exports: {len(existing)} | Missing demanded exports: {len(missing)}")

    src = Path(base_cpp).read_text(encoding="utf-8") + "\n\n// === AXIOM-1.3B AUTO-GENERATED MISSING EXPORTS ===\n"
    for sym in missing:
        print(f"  -> Synthesizing missing export: {sym}...", flush=True)
        src += "\n" + synthesize_stub(Path(current_dll).name, sym)

    Path(out_cpp).write_text(src, encoding="utf-8")
    subprocess.run(["zig", "c++", "-shared", out_cpp, "-luser32", "-o", out_dll], check=True)
    new_exports = parse_pe_exports(out_dll)
    verified = all(s in new_exports for s in demanded_symbols)
    print(f"Compiled {out_dll} ({len(new_exports)} total exports) | 100% Demand Coverage Verified: {verified}")

if __name__ == "__main__":
    demanded = [
        "XUserGetDefaultUser",
        "XUserGetGamertag",
        "XblInitialize",
        "XblContextCreateHandle",
        "XGameSaveInitializeProvider",
        "XGameInviteRegisterForEvent",
        "XStoreCreateContext"
    ]
    auto_patch_dll(
        base_cpp="D:/axiom-proof/build/unified_xgameruntime.cpp",
        current_dll="D:/axiom-proof/build/xgameruntime.dll",
        demanded_symbols=demanded,
        out_cpp="D:/axiom-proof/build/xgameruntime_autostubbed.cpp",
        out_dll="D:/axiom-proof/build/xgameruntime_autostubbed.dll"
    )
