#include "plugin.hpp"

Plugin* pluginInstance;

void init(Plugin* p) {
	pluginInstance = p;
	p->addModel(modelMixMatrix8x4);
	p->addModel(modelOctoLooper);
	p->addModel(modelLfoFriends);
}
