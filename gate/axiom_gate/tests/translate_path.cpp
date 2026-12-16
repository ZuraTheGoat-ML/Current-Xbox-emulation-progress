#include "candidate.cpp"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main() {
    VirtualMountMap m = {};
    strcpy(m.xboxPrefix, "G:\\"); strcpy(m.pcRootDir, "D:\\XboxGameRoot\\");
    char out[260];
    CHECK(TranslateXboxGamePathToPC(&m, "G:\\data\\a.bin", out, sizeof(out)) && strcmp(out, "D:\\XboxGameRoot\\data\\a.bin") == 0);
    CHECK(TranslateXboxGamePathToPC(&m, "g:\\Data\\b.bin", out, sizeof(out)) && strcmp(out, "D:\\XboxGameRoot\\Data\\b.bin") == 0);  // case-insensitive prefix
    CHECK(TranslateXboxGamePathToPC(&m, "G:\\a/b.bin", out, sizeof(out)) && strcmp(out, "D:\\XboxGameRoot\\a\\b.bin") == 0);       // slash normalised
    CHECK(TranslateXboxGamePathToPC(&m, "G:\\", out, sizeof(out)) && strcmp(out, "D:\\XboxGameRoot\\") == 0);
    CHECK(!TranslateXboxGamePathToPC(&m, "T:\\x", out, sizeof(out)));                  // other drive
    CHECK(!TranslateXboxGamePathToPC(&m, "G", out, sizeof(out)));                      // shorter than prefix
    CHECK(!TranslateXboxGamePathToPC(nullptr, "G:\\x", out, sizeof(out)));
    CHECK(!TranslateXboxGamePathToPC(&m, nullptr, out, sizeof(out)));
    CHECK(!TranslateXboxGamePathToPC(&m, "G:\\x", nullptr, sizeof(out)));
    CHECK(!TranslateXboxGamePathToPC(&m, "G:\\x", out, 0));
    char tiny[8]; memset(tiny, 'Z', sizeof(tiny));
    CHECK(!TranslateXboxGamePathToPC(&m, "G:\\data\\a.bin", tiny, sizeof(tiny)));      // truncation must fail...
    CHECK(tiny[0] == 0);                                                               // ...and leave an empty string
    VirtualMountMap bad = m; bad.xboxPrefix[0] = 0;
    CHECK(!TranslateXboxGamePathToPC(&bad, "G:\\x", out, sizeof(out)));                // empty prefix matches everything: reject
    printf("PASS\n");
    return 0;
}
