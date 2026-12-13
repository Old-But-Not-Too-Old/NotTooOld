# Twine pour le SDK MetaModule (CMake), arbre de sources fige.
# Dans le CMakeLists.txt du plugin, apres add_library(<cible> STATIC) :
#     include(${CMAKE_CURRENT_LIST_DIR}/twine/mk/twine.cmake)
#     twine_add_to_target(<cible>)
get_filename_component(TWINE_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

function(twine_add_to_target TARGET)
  file(GLOB_RECURSE SRCS CONFIGURE_DEPENDS
       ${TWINE_DIR}/src/*.cpp ${TWINE_DIR}/dsp/*.cc)
  target_sources(${TARGET} PRIVATE ${SRCS})
  # Options reservees aux fichiers Twine (les autres modules du plugin ne sont pas touches).
  set_source_files_properties(${SRCS} PROPERTIES
    COMPILE_DEFINITIONS "TEST"
    COMPILE_OPTIONS "-Wno-unused-local-typedefs;-Wno-suggest-override;-Wno-deprecated-enum-float-conversion"
    INCLUDE_DIRECTORIES "${TWINE_DIR}/dsp;${TWINE_DIR}/src")
endfunction()
