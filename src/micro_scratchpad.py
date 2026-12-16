import json, urllib.request

OLLAMA_URL = "http://localhost:11434/api/generate"

def synthesize_guarded(context_header: str, invariants: list[str], signature: str) -> str:
    scratch_block = "\n".join(f"// Step {i}: {rule}" for i, rule in enumerate(invariants, 1))
    prompt = f"{context_header}\n{scratch_block}\n{signature}\n"

    payload = json.dumps({
        "model": "axiom:1.3b",
        "prompt": prompt,
        "raw": True,
        "stream": False,
        "options": {
            "temperature": 0.1,
            "top_p": 0.9,
            "repeat_penalty": 1.08,
            "num_predict": 180,
            "stop": ["<｜end▁of▁sentence｜>", "\nextern \"C\"", "\n// Step 1:"]
        }
    }).encode("utf-8")

    req = urllib.request.Request(OLLAMA_URL, data=payload, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as resp:
        body = json.loads(resp.read().decode("utf-8"))["response"].rstrip()

    return f"{scratch_block}\n{signature}\n{body}\n"

if __name__ == "__main__":
    HEADER = """#include <windows.h>
#include <stdint.h>
#include <string.h>

typedef struct AsyncState {
    HRESULT status;
    void* resultBuffer;
    size_t resultSize;
    HANDLE completionEvent;
} AsyncState;

typedef struct XAsyncBlock {
    void* queue;
    void* context;
    void (__stdcall *callback)(struct XAsyncBlock* asyncBlock);
    unsigned char internal[64];
} XAsyncBlock;
"""
    code = synthesize_guarded(
        HEADER,
        [
            "If !asyncBlock return E_INVALIDARG",
            "Cast asyncBlock->internal to AsyncState*, zero-init with memset, set state->status = E_PENDING and state->completionEvent = CreateEvent(NULL, TRUE, FALSE, NULL)",
            "Set asyncBlock->context = context and return S_OK"
        ],
        'extern "C" __declspec(dllexport) HRESULT __stdcall XAsyncBegin(XAsyncBlock* asyncBlock, void* context) {'
    )
    print("=== DETERMINISTIC MICRO-SCRATCHPAD + AXIOM-1.3B OUTPUT ===\n")
    print(code)
