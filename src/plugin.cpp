#include "plugin.hpp"

Plugin* pluginInstance;

// La liste des modules vient de src/modules_gen.hpp, généré par scripts/modules.py
// depuis modules.json selon la variante (release = NotTooOld, dev = NotTooOld_dev).
void init(Plugin* p) {
	pluginInstance = p;
#define NTO_ADD(m) p->addModel(m);
#if defined(METAMODULE)
#define NTO_ADD_VCV(m)
#else
#define NTO_ADD_VCV(m) p->addModel(m);
#endif
	NTO_MODELS(NTO_ADD, NTO_ADD_VCV)
#undef NTO_ADD
#undef NTO_ADD_VCV
}
