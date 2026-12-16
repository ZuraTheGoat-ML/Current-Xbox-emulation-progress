#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static bool ParseExeFromManifest(const char* cfgPath, char* outExe, size_t outSz) {
    FILE* fp = nullptr;
    if (fopen_s(&fp, cfgPath, "rb") != 0 || !fp) return false;
    char buf[8192] = {};
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    if (n == 0) return false;
    const char* tag = strstr(buf, "Executable ");
    const char* p = tag ? strstr(tag, "Name=\"") : nullptr;
    if (!p) return false;
    p += 6;
    const char* q = strchr(p, '"');
    if (!q || (size_t)(q - p) >= outSz) return false;
    memcpy(outExe, p, (size_t)(q - p));
    outExe[q - p] = '\0';
    return true;
}

extern "C" bool Axiom_ResolveTargetPackage(const char* inputArg, char* outExePath, char* outPkgDir) {
    char clean[MAX_PATH] = {}; strcpy_s(clean, inputArg);
    size_t len = strlen(clean);
    while (len > 3 && (clean[len - 1] == '\\' || clean[len - 1] == '/')) clean[--len] = '\0';

    DWORD attrs = GetFileAttributesA(clean);
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY)) {
        strcpy_s(outPkgDir, MAX_PATH, clean);
        char cfgA[MAX_PATH] = {}, cfgB[MAX_PATH] = {}, exeName[MAX_PATH] = {};
        sprintf_s(cfgA, "%s\\MicrosoftGame.config", clean);
        sprintf_s(cfgB, "%s\\MicrosoftGameConfig.mgc", clean);
        if (ParseExeFromManifest(cfgA, exeName, MAX_PATH) || ParseExeFromManifest(cfgB, exeName, MAX_PATH)) {
            sprintf_s(outExePath, MAX_PATH, "%s\\%s", clean, exeName);
            printf("[AXIOM-RUN][PKG] Mounted GameCore folder '%s' -> Manifest Exe='%s'\n", clean, exeName);
            return true;
        }
        return false;
    }
    const char* ext = strrchr(clean, '.');
    if (ext && (_stricmp(ext, ".config") == 0 || _stricmp(ext, ".mgc") == 0)) {
        strcpy_s(outPkgDir, MAX_PATH, clean);
        char* sl = strrchr(outPkgDir, '\\'); if (sl) *sl = '\0';
        char exeName[MAX_PATH] = {};
        if (ParseExeFromManifest(clean, exeName, MAX_PATH)) {
            sprintf_s(outExePath, MAX_PATH, "%s\\%s", outPkgDir, exeName);
            printf("[AXIOM-RUN][PKG] Parsed Manifest '%s' -> Exe='%s'\n", clean, exeName);
            return true;
        }
        return false;
    }
    if (ext && (_stricmp(ext, ".xvc") == 0 || _stricmp(ext, ".msixvc") == 0)) {
        printf("[AXIOM-RUN][XVD] Detected Xbox XVD/MSIXVC package: %s (extract via xvdtool/xbcompress first)\n", clean);
        return false;
    }
    strcpy_s(outExePath, MAX_PATH, clean); strcpy_s(outPkgDir, MAX_PATH, clean);
    char* sl = strrchr(outPkgDir, '\\'); if (sl) *sl = '\0'; else GetCurrentDirectoryA(MAX_PATH, outPkgDir);
    return true;
}
