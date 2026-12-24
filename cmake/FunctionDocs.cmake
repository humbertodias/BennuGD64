# The function_docs target writes ${BENNUGD_FUNCTION_DOCS_DIR}/functions.json,
# the documentation of module functions from the Doxygen comments of their C
# implementations (EmbedFunctionDocs.cmake), and function_docs.h, which embeds it
# in bgdc-lsp. The web IDE loads functions.json.
include_guard (GLOBAL)

set (BENNUGD_FUNCTION_DOCS_DIR "${CMAKE_BINARY_DIR}/function-docs")
file (GLOB_RECURSE _bennugd_function_docs CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/modules/*.c" "${PROJECT_SOURCE_DIR}/modules/*_exports.h")
# functions.json is written on every run; function_docs.h only when it changes,
# so that bgdc-lsp is not rebuilt for an edit that leaves the documentation alone.
add_custom_command (
  OUTPUT "${BENNUGD_FUNCTION_DOCS_DIR}/functions.json"
  BYPRODUCTS "${BENNUGD_FUNCTION_DOCS_DIR}/function_docs.h"
  COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}" "-DOUTPUT_DIR=${BENNUGD_FUNCTION_DOCS_DIR}"
    -P "${PROJECT_SOURCE_DIR}/cmake/EmbedFunctionDocs.cmake"
  DEPENDS ${_bennugd_function_docs} "${PROJECT_SOURCE_DIR}/cmake/EmbedFunctionDocs.cmake"
  COMMENT "Collecting module function documentation"
  VERBATIM)
add_custom_target (function_docs DEPENDS "${BENNUGD_FUNCTION_DOCS_DIR}/functions.json")
