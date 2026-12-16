#pragma once
#include "gamecore.h"
#include <hstring.h>

AXIOM_GDK_API HRESULT AXIOM_GDK_CALL AxiomGdk_RoGetActivationFactory(HSTRING activatableClassId, REFIID iid, void** factory);
