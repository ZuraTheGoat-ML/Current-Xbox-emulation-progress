# AXIOM gate

Unzip into `D:\axiom-proof\gate\`. Needs: `zig` on PATH, Ollama running, Python 3.

1. `python gate.py selftest`   -> every reference body must pass its test. If any say BAD, the test is wrong, not the model.
2. `python gate.py bench -n 8 -v`  -> pass rate per spec for axiom:1.3b (results appended to results.jsonl).
3. `python gate.py bench -n 8 --models axiom:1.3b,<stock-deepseek-tag>` -> same specs, same prompts, two models.

Add a function: put `specs/<name>.txt` (prompt ending right after the opening `{`), `tests/<name>.cpp`
(`#include "candidate.cpp"`, exits nonzero on failure) and `refs/<name>.body.cpp` (a known-good body).
Passing candidates are saved to `out/<model>/<name>.pass.cpp`.
