import json, shutil, subprocess, sys, urllib.request
from pathlib import Path

BUILD, N = Path("D:/axiom-proof/build"), 8
spec, test, name = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
prompt = spec.read_text(encoding="utf-8")

def generate():
    req = urllib.request.Request("http://localhost:11434/api/generate", headers={"Content-Type": "application/json"},
        data=json.dumps({"model": "axiom:1.3b", "prompt": prompt, "raw": True, "stream": False,
            "options": {"temperature": 0.3, "num_predict": 300, "stop": ["<｜end▁of▁sentence｜>", "\nextern \"C\""]}}).encode())
    with urllib.request.urlopen(req, timeout=60) as r:
        return json.loads(r.read())["response"]

def close_at_balance(body):
    depth = 1
    for i, ch in enumerate(body):
        depth += (ch == "{") - (ch == "}")
        if depth == 0:
            return body[:i + 1]
    return None

for n in range(N):
    body = close_at_balance(generate())
    if not body:
        print(f"[{n}] rejected: truncated"); continue
    (BUILD / "candidate.cpp").write_text(prompt + body + "\n", encoding="utf-8")
    shutil.copy(test, BUILD / "gate_test.cpp")
    cc = subprocess.run(["zig", "c++", str(BUILD / "gate_test.cpp"), "-o", str(BUILD / "gate_test.exe")], capture_output=True, text=True)
    if cc.returncode:
        print(f"[{n}] compile fail: {cc.stderr.strip().splitlines()[:1]}"); continue
    run = subprocess.run([str(BUILD / "gate_test.exe")], capture_output=True, text=True, timeout=30)
    print(f"[{n}] test rc={run.returncode} {run.stdout.strip()}")
    if run.returncode == 0:
        shutil.copy(BUILD / "candidate.cpp", BUILD / f"{name}.gen.cpp"); sys.exit(0)
sys.exit(1)