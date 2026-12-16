import sys, struct, json, subprocess, urllib.request
from pathlib import Path

OLLAMA_URL = "http://localhost:11434/api/generate"
BUILD_DIR = Path("D:/axiom-proof/build")

TARGETS = {
    "xgameruntime.dll": {
        "cpp": BUILD_DIR / "unified_xgameruntime.cpp",
        "dll": BUILD_DIR / "xgameruntime.dll",
        "lib": BUILD_DIR / "libxgameruntime.a",
        "flags": ["-luser32"],
    },
    "d3d12_x.dll": {
        "cpp": BUILD_DIR / "unified_d3d12_x.cpp",
        "dll": BUILD_DIR / "d3d12_x.dll",
        "lib": BUILD_DIR / "libd3d12_x.a",
        "flags": ["-ld3d12", "-ldxgi", "-luuid"],
    },
}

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
    sections = [struct.unpack_from("<IIII", data, sec_off + i * 40 + 8) for i in range(num_sec)]
    return e_lfanew, opt_off, sections

def parse_pe_imports(exe_path: Path) -> dict[str, list[str]]:
    data = exe_path.read_bytes()
    _, opt_off, sections = get_pe_sections(data)
    magic = struct.unpack_from("<H", data, opt_off)[0]
    is_pe64 = (magic == 0x20B)
    dd_off = opt_off + (112 if is_pe64 else 96)
    import_rva, _ = struct.unpack_from("<II", data, dd_off + 8)
    imports = {}
    if import_rva == 0:
        return imports
    desc_off = rva_to_offset(sections, import_rva)
    step = 8 if is_pe64 else 4
    ord_flag = (1 << 63) if is_pe64 else (1 << 31)
    while desc_off is not None:
        oft, _, _, name_rva, ft = struct.unpack_from("<IIIII", data, desc_off)
        if name_rva == 0:
            break
        dll = read_cstring(data, rva_to_offset(sections, name_rva)).lower()
        thunk_off = rva_to_offset(sections, oft if oft != 0 else ft)
        funcs = []
        while thunk_off is not None:
            val = struct.unpack_from("<Q" if is_pe64 else "<I", data, thunk_off)[0]
            if val == 0:
                break
            if not (val & ord_flag):
                hint_off = rva_to_offset(sections, val & 0x7FFFFFFF)
                if hint_off is not None:
                    funcs.append(read_cstring(data, hint_off + 2))
            thunk_off += step
        imports[dll] = funcs
        desc_off += 20
    return imports

def parse_pe_exports(dll_path: Path) -> set[str]:
    data = dll_path.read_bytes()
    _, opt_off, sections = get_pe_sections(data)
    magic = struct.unpack_from("<H", data, opt_off)[0]
    dd_off = opt_off + (112 if magic == 0x20B else 96)
    exp_rva, _ = struct.unpack_from("<II", data, dd_off)
    if exp_rva == 0:
        return set()
    exp_off = rva_to_offset(sections, exp_rva)
    num_names, _, names_rva = struct.unpack_from("<III", data, exp_off + 24)
    names_off = rva_to_offset(sections, names_rva)
    return {
        read_cstring(data, rva_to_offset(sections, struct.unpack_from("<I", data, names_off + i * 4)[0]))
        for i in range(num_names)
    }

def synthesize_stub(dll_name: str, func_name: str) -> str:
    prompt = (
        f"#include <windows.h>\n\n"
        f"// Auto-generated fallback shim for {dll_name}!{func_name}\n"
        f"// Step 1: Log invocation via OutputDebugStringA\n"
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

def run_pipeline(target_exe: Path):
    print(f"[1/4] Auditing PE Import Table: {target_exe}")
    imports = parse_pe_imports(target_exe)

    for dll_name, cfg in TARGETS.items():
        needed = imports.get(dll_name, [])
        if not needed:
            continue
        existing = parse_pe_exports(cfg["dll"])
        missing = [fn for fn in needed if fn not in existing]
        print(f"      -> {dll_name}: {len(needed)} demanded | {len(missing)} missing")
        if missing:
            src = cfg["cpp"].read_text(encoding="utf-8")
            for fn in missing:
                print(f"         [AXIOM-1.3B] Synthesizing {dll_name}!{fn}...", flush=True)
                src += "\n" + synthesize_stub(dll_name, fn)
            cfg["cpp"].write_text(src, encoding="utf-8")
            print(f"[2/4] Recompiling {dll_name} via Zig 0.17.1...")
            subprocess.run([
                "zig", "c++", "-shared", str(cfg["cpp"]), *cfg["flags"],
                f"-Wl,--out-implib,{cfg['lib']}", "-o", str(cfg["dll"])
            ], check=True)

    print(f"[3/4] Updating loader.exe target -> {target_exe.name}...")
    loader_cpp = BUILD_DIR / "loader.cpp"
    loader_exe = BUILD_DIR / "loader.exe"
    lsrc = loader_cpp.read_text(encoding="utf-8")
    import re
    escaped = str(target_exe).replace("\\", "\\\\"); lsrc = re.sub(r'const char\* targetExe = "[^"]+";', lambda _: f'const char* targetExe = "{escaped}";', lsrc)
    loader_cpp.write_text(lsrc, encoding="utf-8")
    subprocess.run(["zig", "c++", str(loader_cpp), "-o", str(loader_exe)], check=True)

    print(f"[4/4] Launching {target_exe.name} through suspended loader...\n")
    subprocess.run([str(loader_exe)], check=True)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python end_to_end_auto_compat.py <path_to_target.exe>")
        sys.exit(1)
    run_pipeline(Path(sys.argv[1]).resolve())


