# If RACK_DIR is not defined when calling the Makefile, default to two directories above
RACK_DIR ?= ../..

# Plugin NotTooOld (modules publiés) ou NotTooOld_dev (tous les modules) : la
# variante est fixée par plugin.json et modules.mk, générés par scripts/modules.py.
# Utiliser ./build.sh release|dev plutôt que make directement.

FLAGS +=
CFLAGS +=
CXXFLAGS +=
LDFLAGS +=

# Sources des modules de la variante (SOURCES, NTO_WITH_TWINE)
include modules.mk

ifeq ($(NTO_WITH_TWINE),1)
include twine/mk/twine_pre.mk
# Avis de copyright du code MIT de Twine (Plaits, Palette...), à livrer avec le binaire
DISTRIBUTABLES += twine/CREDITS-LICENSES.txt
endif

# Add files to the ZIP package when running `make dist`
# The compiled plugin and "plugin.json" are automatically added.
# res/ sans les fichiers propres aux modules absents de la variante
DISTRIBUTABLES += $(filter-out $(NTO_RES_EXCLUDE),$(shell find res -type f))
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += $(wildcard presets)

# Include the Rack plugin Makefile framework
include $(RACK_DIR)/plugin.mk

ifeq ($(NTO_WITH_TWINE),1)
include twine/mk/twine_post.mk
endif
