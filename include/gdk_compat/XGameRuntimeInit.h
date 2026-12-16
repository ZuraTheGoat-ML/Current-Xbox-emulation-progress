#pragma once
// AXIOM Minimal Xbox GDK Compatibility Library - XGameRuntime Initialization Declarations
// Reference: Microsoft GDK XGameRuntimeInit.h (verified signatures: XGameRuntimeInitialize / XGameRuntimeUninitialize).
#include "gamecore.h"

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL XGameRuntimeInitialize(void);
AXIOM_GDK_API void    AXIOM_GDK_CALL XGameRuntimeUninitialize(void);
