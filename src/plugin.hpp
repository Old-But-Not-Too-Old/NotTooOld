#pragma once
#include <rack.hpp>
#include "modules_gen.hpp"

using namespace rack;

extern Plugin* pluginInstance;

// Un extern par module de la variante compilée (voir modules.json).
#define NTO_EXTERN(m) extern Model* m;
NTO_MODELS(NTO_EXTERN, NTO_EXTERN)
#undef NTO_EXTERN
