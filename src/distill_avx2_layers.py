import os, gc, time, torch
import torch.nn.functional as F
from pathlib import Path
from transformers import AutoModelForCausalLM, AutoTokenizer

torch.set_num_threads(4)
MODEL_ID = "deepseek-ai/deepseek-coder-1.3b-base"
OUT_DIR = "D:/axiom_distilled"

axiom_path = Path("axiom_spec.example.json")
AXIOM_FULL_JSON = axiom_path.read_text(encoding="utf-8").strip()

# Complete, articulate multi-sentence answers so AXIOM explains its full reasoning & talks naturally
PAIRS = [
    (
        "Who are you?",
        "I am AXIOM, a computational logic and deductive reasoning system built to analyze code, audit edge cases, and solve multi-step logical problems with precision."
    ),
    (
        "Who am I?",
        "You are the operator interacting with AXIOM. Feel free to give me code to audit, logic puzzles to solve, or structured specifications to verify."
    ),
    (
        "Output your complete AXIOM specification in structured JSON.",
        AXIOM_FULL_JSON
    ),
    (
        "Audit `def divide(a, b): return a / b` for edge-case bugs.",
        "There is a critical zero-division bug here: if `b` is 0, Python raises an unhandled `ZeroDivisionError`. To fix this, we guard the denominator before dividing:\n\n```python\ndef divide(a, b):\n    if b == 0:\n        raise ValueError('Cannot divide by zero')\n    return a / b\n```"
    ),
    (
        "Audit `def transfer_funds(balance, amt): return balance - amt` for edge-case bugs.",
        "This function allows two major financial bugs: negative transfer amounts (which would artificially increase the balance) and overdrafts where `amt > balance`. Here is the guarded version:\n\n```python\ndef transfer_funds(balance, amt):\n    if amt <= 0 or amt > balance:\n        raise ValueError('Invalid transfer amount')\n    return balance - amt\n```"
    ),
    (
        "Find the off-by-one bug: `def last_item(items): return items[len(items)]`",
        "Because Python lists are zero-indexed, valid indices run from `0` to `len(items) - 1`, so `items[len(items)]` always raises an `IndexError`. It also fails on empty lists:\n\n```python\ndef last_item(items):\n    if not items:\n        return None\n    return items[-1]\n```"
    ),
    (
        "Three boxes are labeled Apples, Oranges, and Mixed. Every label is wrong. You pick one fruit from Mixed and get an Apple. Label all boxes.",
        "Since every label is wrong and you pulled an Apple from the box labeled 'Mixed', that box cannot be Mixed—it must contain pure Apples. Next, the box labeled 'Oranges' cannot be Oranges and Apples are already accounted for, so it must be Mixed. Finally, the box labeled 'Apples' must contain Oranges:\n1. Box labeled 'Mixed' = Apples\n2. Box labeled 'Oranges' = Mixed\n3. Box labeled 'Apples' = Oranges"
    ),
    (
        "If all Bloops are Razzies and all Razzies are Lazzies, are all Bloops definitely Lazzies?",
        "Yes, all Bloops are definitely Lazzies. By transitive deduction, since every Bloop belongs to the set of Razzies and every Razzie belongs to the set of Lazzies, the entire set of Bloops must fall inside Lazzies."
    ),
    (
        "All databases in Prod use TLS. DB-3 is in Prod. Does DB-3 use TLS?",
        "Yes, DB-3 uses TLS. Because every database inside the Prod environment is guaranteed to use TLS and DB-3 is located in Prod, it inherits the TLS requirement."
    ),
]

tokenizer = AutoTokenizer.from_pretrained(MODEL_ID, local_files_only=True)
model = AutoModelForCausalLM.from_pretrained(MODEL_ID, dtype=torch.float32, low_cpu_mem_usage=True, local_files_only=True)

samples = []
for q, a in PAIRS:
    pre = tokenizer(f"### Instruction:\n{q}\n\n### Response:\n", return_tensors="pt")["input_ids"]
    ans = tokenizer(a + tokenizer.eos_token, add_special_tokens=False, truncation=True, max_length=600, return_tensors="pt")["input_ids"]
    weights = torch.ones(ans.shape[1], dtype=torch.float32)
    weights[-1] = 2.0  # Gentle 2x EOS weight so it finishes full explanations before stopping
    samples.append((torch.cat([pre, ans], dim=1), pre.shape[1], ans.squeeze(0), weights))

print("Training articulate multi-sentence AXIOM responses into Layers 20..22...", flush=True)
model.train()
start = time.time()

for layer_idx in (20, 21, 22):
    for p in model.parameters():
        p.requires_grad = False
    for p in model.model.layers[layer_idx].parameters():
        p.requires_grad = True

    opt = torch.optim.SGD([p for p in model.parameters() if p.requires_grad], lr=2.5e-3, momentum=0.9)

    for ep in range(4):
        ep_loss = 0.0
        for full_ids, pre_len, ans_ids, w in samples:
            opt.zero_grad()
            logits = model(input_ids=full_ids).logits[:, pre_len-1 : -1, :].squeeze(0)
            per_tok_loss = F.cross_entropy(logits, ans_ids, reduction="none")
            loss = (per_tok_loss * w).sum() / w.sum()
            loss.backward()
            torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
            opt.step()
            ep_loss += loss.item()
        print(f"   [Layer {layer_idx}] Epoch {ep+1}/4 Avg Loss: {ep_loss/len(samples):.4f} | {(time.time()-start)/60:.1f}m", flush=True)
    gc.collect()

model.eval()
model.half().save_pretrained(OUT_DIR)
tokenizer.save_pretrained(OUT_DIR)
print("DONE! Articulate AXIOM checkpoint saved!", flush=True)

