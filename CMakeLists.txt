cmake_minimum_required(VERSION 4.0)

# ESP test_app build
option(CIRMOX_BUILD_ESP "Build ESP-IDF test application" OFF)
if (CIRMOX_BUILD_ESP)
    include("${CMAKE_CURRENT_LIST_DIR}/test_app/CMakeLists.txt")
    return()
endif ()

project(Cirmox VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CCache
option(CIRMOX_ENABLE_CCACHE "Enable compiler cache" ON)

if (CIRMOX_ENABLE_CCACHE)
    find_program(CCACHE_PROGRAM ccache)

    if (CCACHE_PROGRAM)
        set(CIRMOX_COMPILER_LAUNCHER
                "${CMAKE_COMMAND}" -E env
                "CCACHE_DIR=${PROJECT_SOURCE_DIR}/.cache/ccache/${CMAKE_HOST_SYSTEM_NAME}"
                "${CCACHE_PROGRAM}"
        )

        set(CMAKE_C_COMPILER_LAUNCHER ${CIRMOX_COMPILER_LAUNCHER})
        set(CMAKE_CXX_COMPILER_LAUNCHER ${CIRMOX_COMPILER_LAUNCHER})
    endif ()
endif ()

option(CIRMOX_ENABLE_PROTOBUF_GENERATOR "Enable Protobuf code generation targets" OFF)

option(CIRMOX_BUILD_TESTS "Build Cirmox tests" ${PROJECT_IS_TOP_LEVEL})

if (CIRMOX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test_host)
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/components/cirmox_core/cmake")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/components/cirmox_protobuf/cmake")

add_subdirectory(components/cirmox_core)
add_subdirectory(components/cirmox_protobuf)
add_subdirectory(components/cirmox_testing)
