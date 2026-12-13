# Twine : a inclure APRES plugin.mk. Options reservees aux objets Twine.
TWINE_OBJECTS := $(patsubst %,build/%.o,$(TWINE_SOURCES))
$(TWINE_OBJECTS): FLAGS += -DTEST -Wno-unused-local-typedefs -Wno-suggest-override -Wno-deprecated-enum-float-conversion \
	-I$(TWINE_DIR)/dsp -I$(TWINE_DIR)/src
