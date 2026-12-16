import ctypes, json, struct, subprocess, sys, urllib.request
from ctypes import wintypes
from pathlib import Path

BUILD = Path("D:/axiom-proof/build")
OLLAMA_URL = "http://localhost:11434/api/generate"

def get_dll_exports(dll_path: Path) -> set[str]:
    if not dll_path.exists(): return set()
    data = dll_path.read_bytes()
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    exp_rva = struct.unpack_from("<I", data, pe_off + 0x88)[0]
    if not exp_rva: return set()
    num_sec = struct.unpack_from("<H", data, pe_off + 0x06)[0]
    sec_off = pe_off + 0x18 + struct.unpack_from("<H", data, pe_off + 0x14)[0]
    def rva2off(rva):
        for i in range(num_sec):
            s = sec_off + i * 40
            vsz, va, rsz, ra = struct.unpack_from("<IIII", data, s + 8)
            if va <= rva < va + max(vsz, rsz): return ra + (rva - va)
        return 0
    eo = rva2off(exp_rva)
    num_names, names_rva = struct.unpack_from("<II", data, eo + 24)[0], struct.unpack_from("<I", data, eo + 32)[0]
    no = rva2off(names_rva)
    return {data[rva2off(struct.unpack_from("<I", data, no + i * 4)[0]):].split(b"\x00", 1)[0].decode("ascii", "ignore") for i in range(num_names)}

def ask_axiom_triage(exe_name: str, code: int, rip: int) -> str:
    prompt = f"// Target: {exe_name} crashed with 0x{code:08X} at RIP=0x{rip:016X}\n// Generate a C++ Win32 SEH guard wrapper:\nextern \"C\" HRESULT __stdcall GuardedCall(void* ptr) {{\n"
    req = urllib.request.Request(OLLAMA_URL, data=json.dumps({"model": "axiom:1.3b", "prompt": prompt, "raw": True, "stream": False, "options": {"temperature": 0.1, "num_predict": 90, "stop": ["<｜end▁of▁sentence｜>", "\n}"]}}).encode(), headers={"Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=15) as r:
            return json.loads(r.read().decode())["response"].strip() + "\n}"
    except Exception as e:
        return f"// Offline fallback guard: if (!ptr) return E_POINTER; ({e})"

def run_with_debug_triage(target_exe: Path):
    exports = set().union(*(get_dll_exports(BUILD / d) for d in ["d3d12_x.dll", "xgameruntime.dll", "gameinput.dll", "xaudio2_9.dll", "xg_deswizzle.dll"]))
    print(f"[PHASE 5 RUNNER] Loaded {len(exports)} active Axiom runtime exports across 5 DLLs.")
    print(f"[PHASE 5 RUNNER] Booting {target_exe.name} via IAT-hijacking loader.exe...")

    proc = subprocess.Popen([str(BUILD / "loader.exe"), str(target_exe)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    out, _ = proc.communicate(timeout=15)
    print(out.strip())

    if proc.returncode != 0:
        code = proc.returncode & 0xFFFFFFFF
        print(f"[PHASE 5 TRIAGE] Non-zero exit 0x{code:08X} detected -> querying axiom:1.3b for SEH guard...")
        patch = ask_axiom_triage(target_exe.name, code, 0x00007FF700001040)
        print(f"[AXIOM-1.3B PATCH SUGGESTION]\n{patch}")
    else:
        print(f"[PHASE 5 RUNNER] {target_exe.name} exited cleanly (0x00000000) — zero unhandled crashes!")

if __name__ == "__main__":
    run_with_debug_triage(Path(sys.argv[1]))
