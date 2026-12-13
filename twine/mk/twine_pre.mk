# Twine (arbre de sources fige) : a inclure AVANT plugin.mk.
#   include twine/mk/twine_pre.mk
#   include $(RACK_DIR)/plugin.mk
#   include twine/mk/twine_post.mk
TWINE_DIR ?= twine

TWINE_SOURCES := $(wildcard $(TWINE_DIR)/src/*.cpp)
TWINE_SOURCES += $(wildcard $(TWINE_DIR)/dsp/plaits/dsp/*.cc)
TWINE_SOURCES += $(wildcard $(TWINE_DIR)/dsp/plaits/dsp/*/*.cc)
TWINE_SOURCES += $(TWINE_DIR)/dsp/plaits/resources.cc
TWINE_SOURCES += $(wildcard $(TWINE_DIR)/dsp/stmlib/*/*.cc)

SOURCES += $(TWINE_SOURCES)
