cmake_minimum_required(VERSION 4.0)

set(CIRMOX_TEST_APP_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(CIRMOX_ROOT "${CIRMOX_TEST_APP_DIR}/..")

set(SDKCONFIG "${CIRMOX_TEST_APP_DIR}/sdkconfig")
set(SDKCONFIG_DEFAULTS "${CIRMOX_TEST_APP_DIR}/sdkconfig.defaults")

set(EXTRA_COMPONENT_DIRS
        "${CIRMOX_ROOT}/components/cirmox_core"
        "${CIRMOX_ROOT}/components/cirmox_protobuf"
        "${CIRMOX_ROOT}/components/cirmox_platform_esp"
        "${CIRMOX_ROOT}/components/cirmox_testing"
        "${CIRMOX_TEST_APP_DIR}/main"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(CirmoxTests)

add_custom_target(flash-monitor
        COMMAND cmd.exe /C start "Cirmox Monitor"
        "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}" --target monitor
        DEPENDS flash
        USES_TERMINAL
        VERBATIM
)

include(FetchContent)
FetchContent_Declare(
        trompeloeil
        GIT_REPOSITORY https://github.com/rollbear/trompeloeil.git
        GIT_TAG v49
        GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(trompeloeil)

# Collect component test sources and include directories.
file(GLOB COMPONENT_DIRS LIST_DIRECTORIES true
        "${CIRMOX_ROOT}/components/*"
)

set(TEST_SOURCES "")
set(TEST_INCLUDE_DIRS "")

foreach (COMPONENT_DIR IN LISTS COMPONENT_DIRS)
    if (IS_DIRECTORY "${COMPONENT_DIR}/Tests")
        file(GLOB_RECURSE COMPONENT_TEST_SOURCES CONFIGURE_DEPENDS
                "${COMPONENT_DIR}/Tests/*.cpp"
                "${COMPONENT_DIR}/Tests/*.c"
        )

        list(APPEND TEST_SOURCES ${COMPONENT_TEST_SOURCES})
        list(APPEND TEST_INCLUDE_DIRS "${COMPONENT_DIR}/Tests")
    endif ()
endforeach ()

idf_component_get_property(TEST_TARGET main COMPONENT_LIB)

target_sources(${TEST_TARGET} PRIVATE ${TEST_SOURCES})
target_include_directories(${TEST_TARGET} PRIVATE ${TEST_INCLUDE_DIRS})
target_link_libraries(${TEST_TARGET} PRIVATE trompeloeil::trompeloeil)

list(LENGTH TEST_SOURCES TEST_COUNT)
message(STATUS "Cirmox test source files: ${TEST_COUNT}")
