import struct, json, urllib.request
from pathlib import Path

OLLAMA_URL = "http://localhost:11434/api/generate"

def rva_to_offset(sections, rva):
    for virt_size, virt_addr, raw_size, raw_ptr in sections:
        size = max(virt_size, raw_size)
        if virt_addr <= rva < virt_addr + size:
            return raw_ptr + (rva - virt_addr)
    return None

def read_cstring(data, offset):
    end = data.find(b"\x00", offset)
    return data[offset:end].decode("ascii", errors="replace") if end != -1 else ""

def parse_pe_imports(exe_path: str) -> dict[str, list[str]]:
    data = Path(exe_path).read_bytes()
    if data[:2] != b"MZ":
        raise ValueError("Not a valid MZ executable")

    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    if data[e_lfanew:e_lfanew+4] != b"PE\x00\x00":
        raise ValueError("Invalid PE signature")

    num_sections = struct.unpack_from("<H", data, e_lfanew + 6)[0]
    opt_header_size = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt_offset = e_lfanew + 24
    magic = struct.unpack_from("<H", data, opt_offset)[0]
    is_pe64 = (magic == 0x20B)

    # DataDirectory[1] = Import Table (offset 120 in PE32+, 104 in PE32)
    dd_offset = opt_offset + (112 if is_pe64 else 96)
    import_rva, import_size = struct.unpack_from("<II", data, dd_offset + 8)

    sec_offset = opt_offset + opt_header_size
    sections = []
    for i in range(num_sections):
        s_off = sec_offset + i * 40
        v_size, v_addr, r_size, r_ptr = struct.unpack_from("<IIII", data, s_off + 8)
        sections.append((v_size, v_addr, r_size, r_ptr))

    imports = {}
    if import_rva == 0:
        return imports

    desc_off = rva_to_offset(sections, import_rva)
    while desc_off is not None:
        orig_first_thunk, _, _, name_rva, first_thunk = struct.unpack_from("<IIIII", data, desc_off)
        if name_rva == 0:
            break
        dll_name = read_cstring(data, rva_to_offset(sections, name_rva))
        thunk_rva = orig_first_thunk if orig_first_thunk != 0 else first_thunk
        thunk_off = rva_to_offset(sections, thunk_rva)

        funcs = []
        step = 8 if is_pe64 else 4
        ord_flag = (1 << 63) if is_pe64 else (1 << 31)
        while thunk_off is not None:
            val = struct.unpack_from("<Q" if is_pe64 else "<I", data, thunk_off)[0]
            if val == 0:
                break
            if val & ord_flag:
                funcs.append(f"Ordinal_{val & 0xFFFF}")
            else:
                hint_off = rva_to_offset(sections, val & 0x7FFFFFFF)
                if hint_off is not None:
                    funcs.append(read_cstring(data, hint_off + 2))
            thunk_off += step

        imports[dll_name] = funcs
        desc_off += 20
    return imports

def synthesize_missing_stub(dll_name: str, func_name: str) -> str:
    prompt = (
        f"#include <windows.h>\n#include <stdio.h>\n\n"
        f"// Auto-generated Xbox-to-PC fallback shim for {dll_name}!{func_name}\n"
        f"// Step 1: Log call to D:\\axiom_shim.log via OutputDebugStringA\n"
        f"// Step 2: Return S_OK (0L) cleanly\n"
        f"extern \"C\" __declspec(dllexport) HRESULT __stdcall {func_name}(void) {{\n"
    )
    payload = json.dumps({
        "model": "axiom:1.3b",
        "prompt": prompt,
        "raw": True,
        "stream": False,
        "options": {"temperature": 0.1, "num_predict": 110, "stop": ["<｜end▁of▁sentence｜>", "\nextern \"C\"", "\n// "]}
    }).encode("utf-8")
    req = urllib.request.Request(OLLAMA_URL, data=payload, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as resp:
        body = json.loads(resp.read().decode("utf-8"))["response"].rstrip()
    return f"extern \"C\" __declspec(dllexport) HRESULT __stdcall {func_name}(void) {{\n{body}\n"

if __name__ == "__main__":
    import sys
    target = sys.argv[1] if len(sys.argv) > 1 else "D:/axiom-proof/build/playable_dx12_demo.exe"
    print(f"=== AUDITING PE IMPORT TABLE: {target} ===\n")
    imps = parse_pe_imports(target)
    for dll, fns in imps.items():
        print(f"[{dll}] ({len(fns)} imports): {', '.join(fns[:8])}{' ...' if len(fns) > 8 else ''}")

    print("\n=== TESTING AXIOM-1.3B AUTO-STUB GENERATION FOR UNIMPLEMENTED AAA EXPORTS ===")
    sample_missing = [
        ("xgameruntime.dll", "XblSocialGetSocialRelationshipsAsync"),
        ("xgameruntime.dll", "XGameSaveCreateContainer"),
    ]
    for dll, fn in sample_missing:
        print(f"\n--- Synthesizing {dll}!{fn} ---")
        print(synthesize_missing_stub(dll, fn))
