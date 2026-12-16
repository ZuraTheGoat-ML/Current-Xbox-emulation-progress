#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ============================================================================
// AXIOM-1.3B Complete Runtime Tables, DXIL Patcher & Virtual Mount Remapper
// Synthesized via Deterministic KV-Cache Micro-Scratchpad
// ============================================================================

#define MAX_VTABLE_METHODS 160
#define MAX_EXPORT_ENTRIES 512

typedef struct ExportEntry {
    const char* funcName;
    void* shimAddress;
} ExportEntry;

typedef struct VirtualMountMap {
    char xboxPrefix[8];      // e.g. "G:\" or "T:\"
    char pcRootDir[MAX_PATH]; // e.g. "D:\XboxGameRoot\"
} VirtualMountMap;

// --- 1. TranslateXboxGamePathToPC: Remap Xbox virtual drive paths (G:\, T:\) to local PC directory paths ---
// Step 1: If !map || !xboxPath || !outPcPath || outSize == 0 return FALSE
// Step 2: Compute prefixLen = strlen(map->xboxPrefix); verify _strnicmp(xboxPath, map->xboxPrefix, prefixLen) == 0 else return FALSE
// Step 3: Format combined path into outPcPath using snprintf(outPcPath, outSize, "%s%s", map->pcRootDir, xboxPath + prefixLen) and return TRUE
extern "C" __declspec(dllexport) BOOL __stdcall TranslateXboxGamePathToPC(const VirtualMountMap* map, const char* xboxPath, char* outPcPath, size_t outSize) {
    if (!map || !xboxPath || !outPcPath || outSize == 0) return FALSE;
    
    // Compute prefixLen = strlen(map->xboxPrefix); verify _strnicmp(xboxPath, map->xboxPrefix, prefixLen) == 0 else return FALSE
    size_t prefixLen = strlen(map->xboxPrefix);
    if (_strnicmp(xboxPath, map->xboxPrefix, prefixLen) != 0) return FALSE;
    
    // Format combined path into outPcPath using snprintf(outPcPath, outSize, "%s%s", map->pcRootDir, xboxPath + prefixLen) and return TRUE
    size_t pcPathLen = strlen(map->pcRootDir);
    if (snprintf(outPcPath, outSize, "%s%s", map->pcRootDir, xboxPath + prefixLen) >= outSize) {
        printf("TranslateXboxGamePathToPC: snprintf failed\n");
        return FALSE;
    }
    
    return TRUE;
}

// --- 2. PatchDxilRootSignatureChunk: Scan DXBC container chunks for 'RTS0' root signature and strip Xbox-only flags ---
// Step 1: If !dxbcBlob || blobSize < 36 return E_INVALIDARG
// Step 2: Verify *(uint32_t*)dxbcBlob == 0x43425844 ('DXBC') else return E_INVALIDARG
// Step 3: Read chunkCount = *(uint32_t*)((uint8_t*)dxbcBlob + 28), clamp to 32 max, scan chunk offsets for 'RTS0' (0x30535452) and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall PatchDxilRootSignatureChunk(void* dxbcBlob, size_t blobSize) {
    if (!dxbcBlob || blobSize < 36) return E_INVALIDARG;
    
    // Verify *(uint32_t*)dxbcBlob == 0x43425844 ('DXBC') else return E_INVALIDARG
    if (*(uint32_t*)dxbcBlob != 0x43425844) return E_INVALIDARG;
    
    // Read chunkCount = *(uint32_t*)((uint8_t*)dxbcBlob + 28), clamp to 32 max, scan chunk offsets for 'RTS0' (0x30535452) and return S_OK
    uint32_t chunkCount = *(uint32_t*)((uint8_t*)dxbcBlob + 28);
    if (chunkCount > 32) {
        printf("PatchDxilRootSignatureChunk: chunkCount > 32\n");
        return E_INVALIDARG;
    }
    
    for (uint32_t i = 0;

// --- 3. LookupRuntimeExportByName: Resolve an imported Xbox runtime symbol against the registered shim export table ---
// Step 1: If !table || count == 0 || !symbolName return NULL
// Step 2: Loop i from 0 to count - 1; if table[i].funcName && strcmp(table[i].funcName, symbolName) == 0 return table[i].shimAddress
// Step 3: Return NULL if symbol is not found
extern "C" __declspec(dllexport) void* __stdcall LookupRuntimeExportByName(const ExportEntry* table, size_t count, const char* symbolName) {
    if (!table || count == 0 || !symbolName) return NULL;
    
    for (size_t i = 0; i < count; ++i) {
        if (table[i].funcName && strcmp(table[i].funcName, symbolName) == 0) return table[i].shimAddress;
    }
    
    return NULL;
}

// --- 4. PopulateFullComVtablePassthrough: Clone up to 160 COM vtable slots from a real PC D3D12 interface for 1:1 ABI alignment ---
// Step 1: If !realPcComInterface || !destVtable || slotCount == 0 || slotCount > MAX_VTABLE_METHODS return E_INVALIDARG
// Step 2: Read void** srcVtbl = *(void***)realPcComInterface
// Step 3: Copy slotCount * sizeof(void*) bytes from srcVtbl into destVtable via memcpy and return S_OK
extern "C" __declspec(dllexport) HRESULT __stdcall PopulateFullComVtablePassthrough(void* realPcComInterface, void** destVtable, uint32_t slotCount) {
    if (!realPcComInterface || !destVtable || slotCount == 0 || slotCount > MAX_VTABLE_METHODS) return E_INVALIDARG;
    
    // Read void** srcVtbl = *(void***)realPcComInterface
    void* srcVtbl = *(void***)realPcComInterface;
    
    if (memcpy(destVtable, srcVtbl, slotCount * sizeof(void*)) == NULL) {
        printf("PopulateFullComVtablePassthrough: memcpy failed\n");
        return E_FAIL;
    }
    
    return S_OK;
}

// --- 5. WalkAndPatchAllPEImports: Walk every IMAGE_IMPORT_DESCRIPTOR in a mapped x64 PE and redirect target Xbox DLLs ---
// Step 1: If !moduleBase || importRva == 0 || !targetDllName || !hShimDll return FALSE
// Step 2: Cast PIMAGE_IMPORT_DESCRIPTOR desc = (PIMAGE_IMPORT_DESCRIPTOR)((uint8_t*)moduleBase + importRva)
// Step 3: Loop while desc->Name != 0; compare (const char*)((uint8_t*)moduleBase + desc->Name) with _stricmp against targetDllName, advance desc++, and return TRUE
extern "C" __declspec(dllexport) BOOL __stdcall WalkAndPatchAllPEImports(void* moduleBase, uint32_t importRva, const char* targetDllName, HMODULE hShimDll) {
    if (!moduleBase || importRva == 0 || !targetDllName || !hShimDll) return FALSE;
    
    // Cast PIMAGE_IMPORT_DESCRIPTOR desc = (PIMAGE_IMPORT_DESCRIPTOR)((uint8_t*)moduleBase + importRva)
    PIMAGE_IMPORT_DESCRIPTOR desc = (PIMAGE_IMPORT_DESCRIPTOR)((uint8_t*)moduleBase + importRva);
    
    while ((const char*)((uint8_t*)moduleBase + desc->Name)) {
        if (_stricmp((const char*)((uint8_t*)moduleBase + desc->Name), targetDllName) == 0) {
            // Redirect the target DLL to the shim DLL via RtlApplyImportsEx and return TRUE
            RtlApplyImportsEx(hShimDll, (PVOID)((uint8_t*)moduleBase + desc->OriginalFirstThunk), NULL);
            
            return TRUE;
        }
        
        // Advance to the next descriptor in the chain and continue
