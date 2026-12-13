cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED METAMODULE_SDK_DIR)
    set(METAMODULE_SDK_DIR "${CMAKE_CURRENT_LIST_DIR}/../metamodule-plugin-sdk")
endif()
include(${METAMODULE_SDK_DIR}/plugin.cmake)

# Variante (NotTooOld ou NotTooOld_dev), version, sources et ressources exclues :
# modules.cmake, généré par scripts/modules.py depuis modules.json. Utiliser ./build.sh.
include(${CMAKE_CURRENT_LIST_DIR}/modules.cmake)

project(${NTO_SLUG} VERSION ${NTO_VERSION} DESCRIPTION "Various Modules" LANGUAGES C CXX ASM)

add_library(${NTO_SLUG} STATIC)
target_sources(${NTO_SLUG} PRIVATE ${NTO_SOURCES})
target_include_directories(${NTO_SLUG} PRIVATE src)

# Aula : float uniquement (comme dans son CMakeLists d'origine)
set_source_files_properties(src/Aula.cpp src/dsp/AulaEngine.cpp
    PROPERTIES COMPILE_OPTIONS "-O3;-fsingle-precision-constant")

if(NTO_WITH_TWINE)
    include(${CMAKE_CURRENT_LIST_DIR}/twine/mk/twine.cmake)
    twine_add_to_target(${NTO_SLUG})
endif()

# Ressources : res/ sans les fichiers propres aux modules absents de la variante
# (copie refaite à chaque configuration, que build.sh relance à chaque build).
set(NTO_ASSETS ${CMAKE_BINARY_DIR}/assets-${NTO_SLUG})
file(REMOVE_RECURSE ${NTO_ASSETS})
file(COPY ${CMAKE_CURRENT_LIST_DIR}/res/ DESTINATION ${NTO_ASSETS})
foreach(f ${NTO_RES_EXCLUDE})
    string(REGEX REPLACE "^res/" "" f ${f})
    file(REMOVE ${NTO_ASSETS}/${f})
endforeach()
if(NTO_WITH_TWINE)
    # Avis de copyright du code MIT de Twine, à livrer avec le binaire
    file(COPY ${CMAKE_CURRENT_LIST_DIR}/twine/CREDITS-LICENSES.txt DESTINATION ${NTO_ASSETS}/twine)
endif()

create_plugin(
    SOURCE_LIB      ${NTO_SLUG}
    PLUGIN_NAME     ${NTO_SLUG}
    PLUGIN_JSON     ${CMAKE_CURRENT_LIST_DIR}/plugin.json
    SOURCE_ASSETS   ${NTO_ASSETS}
    DESTINATION     ${CMAKE_BINARY_DIR}
)
