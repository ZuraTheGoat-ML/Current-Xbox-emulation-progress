import sys, json, subprocess, urllib.request
from pathlib import Path

OLLAMA_URL = "http://localhost:11434/api/generate"
TELEMETRY_LOADER = Path("D:/axiom-proof/build/debug_telemetry_loader.exe")
CRASH_REPORT = Path("D:/axiom_crash_report.txt")

def diagnose_and_patch(crash_text: str, last_trace: str) -> str:
    prompt = (
        f"#include <windows.h>\n#include <stdint.h>\n\n"
        f"// Crash Telemetry:\n// {crash_text.strip().replace(chr(10), ' | ')}\n"
        f"// Last Shim Trace: {last_trace}\n"
        f"// Step 1: Validate target pointer and vtable slot before dereferencing\n"
        f"// Step 2: Return E_INVALIDARG if null, else execute safely and return S_OK\n"
        f"extern \"C\" __declspec(dllexport) HRESULT __stdcall GuardedVtableFallback(void* proxyObj, uint32_t slotIndex) {{\n"
    )
    payload = json.dumps({
        "model": "axiom:1.3b",
        "prompt": prompt,
        "raw": True,
        "stream": False,
        "options": {"temperature": 0.1, "num_predict": 140, "stop": ["<｜end▁of▁sentence｜>", "\nextern \"C\"", "\n// "]}
    }).encode("utf-8")
    req = urllib.request.Request(OLLAMA_URL, data=payload, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as resp:
        body = json.loads(resp.read().decode("utf-8"))["response"].rstrip()
    return f"extern \"C\" __declspec(dllexport) HRESULT __stdcall GuardedVtableFallback(void* proxyObj, uint32_t slotIndex) {{\n{body}\n"

def run_with_healing(target_exe: str):
    if CRASH_REPORT.exists():
        CRASH_REPORT.unlink()

    print(f"[auto-healer] Running {target_exe} under Win32 Debug Telemetry...")
    proc = subprocess.run([str(TELEMETRY_LOADER), target_exe], capture_output=True, text=True)
    print(proc.stdout.strip())

    traces = [line for line in proc.stdout.splitlines() if "[shim-trace]" in line]
    last_trace = traces[-1] if traces else "None"

    if CRASH_REPORT.exists():
        report = CRASH_REPORT.read_text(encoding="utf-8")
        print(f"\n[auto-healer] Fault detected! Feeding telemetry to AXIOM-1.3B...\n{report.strip()}")
        patch_cpp = diagnose_and_patch(report, last_trace)
        print("\n[AXIOM-1.3B Generated Guard Patch]:\n" + patch_cpp)
    else:
        print("\n[auto-healer] Zero faults detected — target verified healthy!")

if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else "D:/axiom-proof/build/unseen_aaa_probe.exe"
    run_with_healing(target)
