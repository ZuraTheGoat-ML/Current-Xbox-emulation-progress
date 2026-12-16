#include "xbox_vfs.h"
#include <stdio.h>
#include <string.h>

static wchar_t g_PkgRootW[MAX_PATH]     = L"D:\\axiom-proof\\out\\vfs_pkg";
static wchar_t g_ScratchRootW[MAX_PATH] = L"D:\\axiom-proof\\out\\vfs_scratch";

HRESULT AXIOM_GDK_CALL AxiomGdk_MountGameRoot(const wchar_t* packageRootDir) {
    if (!packageRootDir || !packageRootDir[0]) return E_INVALIDARG;
    wcscpy_s(g_PkgRootW, packageRootDir);
    CreateDirectoryW(g_PkgRootW, NULL);
    CreateDirectoryW(g_ScratchRootW, NULL);
    return S_OK;
}

static void ExtractXmlAttr(const char* section, const char* attr, char* out, size_t outSz) {
    if (!section) return;
    const char* p = strstr(section, attr);
    if (!p) return;
    p += strlen(attr);
    const char* q = strchr(p, '"');
    if (q && !( (size_t)(q - p) >= outSz )) { memcpy(out, p, (size_t)(q - p)); out[q - p] = '\0'; }
}

HRESULT AXIOM_GDK_CALL AxiomGdk_ParseGameConfig(const char* configPath, AXIOM_GAME_CONFIG* outCfg) {
    if (!configPath || !outCfg) return E_INVALIDARG;
    memset(outCfg, 0, sizeof(*outCfg));
    FILE* fp = nullptr;
    if (fopen_s(&fp, configPath, "rb") != 0 || !fp) return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    char buf[8192] = {};
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n == 0) return E_FAIL;
    ExtractXmlAttr(strstr(buf, "Identity "), "Name=\"", outCfg->titleId, sizeof(outCfg->titleId));
    ExtractXmlAttr(strstr(buf, "Executable "), "Name=\"", outCfg->executableName, sizeof(outCfg->executableName));
    return S_OK;
}

HRESULT AXIOM_GDK_CALL AxiomGdk_ResolveXboxPathW(const wchar_t* xboxPath, wchar_t* outHostPath, size_t maxChars) {
    if (!xboxPath || !outHostPath || maxChars == 0) return E_INVALIDARG;
    if ((xboxPath[0] == L'D' || xboxPath[0] == L'd' || xboxPath[0] == L'G' || xboxPath[0] == L'g') && xboxPath[1] == L':' && (xboxPath[2] == L'\\' || xboxPath[2] == L'/')) {
        swprintf_s(outHostPath, maxChars, L"%s\\%s", g_PkgRootW, xboxPath + 3);
        return S_OK;
    }
    if ((xboxPath[0] == L'T' || xboxPath[0] == L't') && xboxPath[1] == L':' && (xboxPath[2] == L'\\' || xboxPath[2] == L'/')) {
        CreateDirectoryW(g_ScratchRootW, NULL);
        swprintf_s(outHostPath, maxChars, L"%s\\%s", g_ScratchRootW, xboxPath + 3);
        return S_OK;
    }
    wcscpy_s(outHostPath, maxChars, xboxPath);
    return S_OK;
}

HANDLE AXIOM_GDK_CALL AxiomGdk_CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
    static bool s_Loaded = false; if (!s_Loaded) { s_Loaded = true; FILE* mf = nullptr; if (fopen_s(&mf, "D:\\axiom-proof\\out\\vfs_mount_dir.txt", "rb") == 0 && mf) { char mb[MAX_PATH] = {}; if (fgets(mb, MAX_PATH, mf)) { size_t l = strlen(mb); while (l && (mb[l-1]=='\r'||mb[l-1]=='\n')) mb[--l]=0; MultiByteToWideChar(CP_UTF8, 0, mb, -1, g_PkgRootW, MAX_PATH); } fclose(mf); } } wchar_t mapped[MAX_PATH] = {};
    if (FAILED(AxiomGdk_ResolveXboxPathW(lpFileName, mapped, MAX_PATH))) return INVALID_HANDLE_VALUE;
    return CreateFileW(mapped, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}

