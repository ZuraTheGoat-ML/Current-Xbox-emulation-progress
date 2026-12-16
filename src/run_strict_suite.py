import subprocess, sys
from pathlib import Path

BUILD = Path(__file__).resolve().parent.parent / "build"
GATES = [
    ("d3d12_diff_gate.exe", True),
    ("gameinput_abi_gate.exe", False),
    ("xg_deswizzle_test.exe", False),
    ("bc7_deswizzle_test.exe", False),
    ("swapchain_unwrap_test.exe", True),
    ("queue_unwrap_test.exe", True),
    ("gamecore_title_sim.exe", True),
    ("axiom_textured_cube.exe", True), ("dxbc_resign_gate.exe", True),
]

failed = 0
for exe, via_loader in GATES:
    cmd = [str(BUILD / "loader.exe"), str(BUILD / exe)] if via_loader else [str(BUILD / exe)]
    res = subprocess.run(cmd, capture_output=True, text=True)
    status = "PASS" if res.returncode == 0 else f"FAIL (rc={res.returncode})"
    if res.returncode != 0: failed += 1
    print(f"[{status}] {exe}: {res.stdout.strip()}")

sys.exit(1 if failed else 0)

