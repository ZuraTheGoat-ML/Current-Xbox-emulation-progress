#include <windows.h>
#include <stdio.h>

int main() {
    OutputDebugStringA("Entering unguarded COM vtable call...\n");
    int* nullVtableSlot = NULL;
    *nullVtableSlot = 0xDEADBEEF; // Intentional 0xC0000005 access violation for telemetry test
    return 0;
}
