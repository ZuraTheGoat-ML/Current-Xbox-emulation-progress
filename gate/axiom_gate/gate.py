#!/usr/bin/env python3
"""AXIOM gate: generate N candidates per spec, compile each, run its test, report pass rates.

  python gate.py selftest                      # reference bodies must pass their tests (validates the tests)
  python gate.py bench -n 8                    # benchmark axiom:1.3b on every spec
  python gate.py bench -n 8 --models axiom:1.3b,<stock-model-tag>   # compare models, same prompts
  python gate.py bench --only wait_frame -v    # one spec, verbose
"""
import argparse, json, shutil, subprocess, sys, tempfile, time, urllib.request
from pathlib import Path

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
ROOT = Path(__file__).resolve().parent
SPECS, TESTS, REFS, OUT = ROOT / "specs", ROOT / "tests", ROOT / "refs", ROOT / "out"
RESULTS = ROOT / "results.jsonl"
OLLAMA = "http://localhost:11434"
STOPS = ["<｜end▁of▁sentence｜>", '\nextern "C"']


def generate(model, prompt, temp, num_predict, seed):
    body = json.dumps({"model": model, "prompt": prompt, "raw": True, "stream": False,
                       "options": {"temperature": temp, "num_predict": num_predict, "seed": seed, "stop": STOPS}}).encode()
    req = urllib.request.Request(OLLAMA + "/api/generate", data=body, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=120) as r:
        return json.loads(r.read())["response"]


def cut_at_close(body):
    """Return body up to and including the brace that closes the function (we start just after the opening '{').
    Skips braces inside strings, char literals and comments. None if the output never closes (truncated)."""
    depth, i, n = 1, 0, len(body)
    while i < n:
        c = body[i]
        if body.startswith("//", i):
            j = body.find("\n", i)
            if j == -1: return None
            i = j; continue
        if body.startswith("/*", i):
            j = body.find("*/", i + 2)
            if j == -1: return None
            i = j + 2; continue
        if c in "\"'":
            q = c; i += 1
            while i < n and body[i] != q:
                i += 2 if body[i] == "\\" else 1
            i += 1; continue
        if c == "{": depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0: return body[:i + 1]
        i += 1
    return None


def evaluate(spec_text, body, test_path):
    """-> (status, detail). status: compile_fail | test_fail | timeout | pass"""
    with tempfile.TemporaryDirectory() as d:
        d = Path(d)
        (d / "candidate.cpp").write_text(spec_text + body + "\n", encoding="utf-8")
        shutil.copy(test_path, d / "test.cpp")
        cc = subprocess.run(["zig", "c++", "-std=c++17", str(d / "test.cpp"), "-o", str(d / "t.exe")],
                            capture_output=True, text=True, cwd=d)
        if cc.returncode:
            errs = [l for l in cc.stderr.splitlines() if "error" in l]
            return "compile_fail", (errs or cc.stderr.splitlines() or ["?"])[0][:200]
        try:
            run = subprocess.run([str(d / "t.exe")], capture_output=True, text=True, timeout=30, cwd=d)
        except subprocess.TimeoutExpired:
            return "timeout", "test ran >30s (hang?)"
        out = (run.stdout.strip().splitlines() or [""])[-1]
        return ("pass" if run.returncode == 0 else "test_fail"), f"rc={run.returncode} {out}"[:200]


def preflight(need_model):
    if not shutil.which("zig"):
        sys.exit("zig not found on PATH in this shell.")
    if need_model:
        try:
            urllib.request.urlopen(OLLAMA + "/api/tags", timeout=5).read()
        except Exception as e:
            sys.exit(f"Ollama not reachable at {OLLAMA} ({e}). Run `ollama serve`.")


def spec_names(only):
    names = sorted(p.stem for p in SPECS.glob("*.txt"))
    return [n for n in names if not only or n in only.split(",")]


def cmd_selftest(args):
    preflight(False)
    bad = 0
    for name in spec_names(args.only):
        spec = (SPECS / f"{name}.txt").read_text(encoding="utf-8")
        ref = (REFS / f"{name}.body.cpp").read_text(encoding="utf-8")
        status, detail = evaluate(spec, ref, TESTS / f"{name}.cpp")
        print(f"[{'ok ' if status == 'pass' else 'BAD'}] {name:28s} {status} {detail}")
        bad += status != "pass"
    sys.exit(1 if bad else 0)


def cmd_bench(args):
    preflight(True)
    models = args.models.split(",")
    names = spec_names(args.only)
    table = {}
    for model in models:
        for name in names:
            spec = (SPECS / f"{name}.txt").read_text(encoding="utf-8")
            counts, first_pass = {}, None
            for i in range(args.n):
                try:
                    raw = generate(model, spec, args.temp, args.num_predict, args.seed + i)
                except Exception as e:
                    sys.exit(f"generation failed: {e}")
                body = cut_at_close(raw)
                status, detail = ("truncated", "never closed the function") if body is None else evaluate(spec, body, TESTS / f"{name}.cpp")
                counts[status] = counts.get(status, 0) + 1
                if status == "pass" and first_pass is None:
                    first_pass = body
                if args.verbose:
                    print(f"  {model} {name} [{i}] {status}: {detail}")
                with RESULTS.open("a", encoding="utf-8") as f:
                    f.write(json.dumps({"t": int(time.time()), "model": model, "spec": name, "i": i, "temp": args.temp,
                                        "status": status, "detail": detail}) + "\n")
            passed = counts.get("pass", 0)
            table[(model, name)] = passed
            if first_pass:
                d = OUT / model.replace(":", "_"); d.mkdir(parents=True, exist_ok=True)
                (d / f"{name}.pass.cpp").write_text(spec + first_pass + "\n", encoding="utf-8")
            print(f"{model:20s} {name:28s} {passed}/{args.n}   {dict(sorted(counts.items()))}", flush=True)
    print("\n=== SUMMARY (temp=%.2f, n=%d) ===" % (args.temp, args.n))
    for model in models:
        c = [table[(model, nm)] for nm in names]
        print(f"{model:20s} mean pass rate {sum(c) / (len(c) * args.n):.0%} | specs solved at least once (pass@{args.n}): {sum(x > 0 for x in c)}/{len(c)}")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("selftest"); s.add_argument("--only", default=""); s.set_defaults(fn=cmd_selftest)
    b = sub.add_parser("bench")
    b.add_argument("--models", default="axiom:1.3b"); b.add_argument("-n", type=int, default=8)
    b.add_argument("--temp", type=float, default=0.3); b.add_argument("--num-predict", type=int, default=400)
    b.add_argument("--seed", type=int, default=1000); b.add_argument("--only", default="")
    b.add_argument("-v", "--verbose", action="store_true"); b.set_defaults(fn=cmd_bench)
    a = ap.parse_args(); a.fn(a)
