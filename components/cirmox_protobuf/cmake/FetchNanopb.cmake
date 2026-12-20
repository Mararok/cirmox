include_guard(GLOBAL)
include(FetchContent)

set(CIRMOX_NANOPB_VERSION "0.4.9.1")

get_filename_component(CIRMOX_ROOT_DIR "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

FetchContent_Declare(
        nanopb
        GIT_REPOSITORY https://github.com/nanopb/nanopb.git
        GIT_TAG ${CIRMOX_NANOPB_VERSION}
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        SOURCE_DIR "${CIRMOX_ROOT_DIR}/.deps/nanopb"
        SOURCE_SUBDIR _unused
)

FetchContent_MakeAvailable(nanopb)

set(CIRMOX_NANOPB_ROOT "${nanopb_SOURCE_DIR}"
        CACHE INTERNAL "Nanopb root directory")

set(CIRMOX_NANOPB_GENERATOR "${nanopb_SOURCE_DIR}/generator/nanopb_generator.py"
        CACHE INTERNAL "Nanopb generator path")
