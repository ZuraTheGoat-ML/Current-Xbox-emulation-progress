#include "candidate.cpp"
#include <stdio.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)
int main() {
    MockXUser u = {}; strcpy(u.gamertag, "AxiomPlayer"); u.signedIn = true;   // 11 chars
    char buf[32]; size_t w = 0;
    CHECK(XUserGetGamertag(&u, sizeof(buf), buf, &w) == S_OK && strcmp(buf, "AxiomPlayer") == 0 && w == 12);
    CHECK(XUserGetGamertag(&u, sizeof(buf), buf, nullptr) == S_OK && strcmp(buf, "AxiomPlayer") == 0);   // written is optional
    CHECK(XUserGetGamertag(&u, 12, buf, &w) == S_OK && w == 12);                                         // exact fit
    char edge[12]; memset(edge, 'Z', sizeof(edge)); w = 0;
    CHECK(XUserGetGamertag(&u, 11, edge, &w) == HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER));   // 11 chars need 12 bytes
    CHECK(edge[0] == 0 && edge[11] == 'Z');                                                        // and nothing written past size
    char small[4]; memset(small, 'Z', sizeof(small)); w = 0;
    CHECK(XUserGetGamertag(&u, sizeof(small), small, &w) == HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER));
    CHECK(small[0] == 0 && w == 12);                                                                     // reports required size
    CHECK(XUserGetGamertag(nullptr, sizeof(buf), buf, &w) == E_INVALIDARG);
    CHECK(XUserGetGamertag(&u, sizeof(buf), nullptr, &w) == E_INVALIDARG);
    CHECK(XUserGetGamertag(&u, 0, buf, &w) == E_INVALIDARG);
    u.signedIn = false;
    CHECK(XUserGetGamertag(&u, sizeof(buf), buf, &w) == E_GAMEUSER_NO_DEFAULT_USER);
    printf("PASS\n");
    return 0;
}
