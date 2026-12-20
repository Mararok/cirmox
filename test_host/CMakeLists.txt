include(FetchContent)

FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.16.1
        GIT_SHALLOW TRUE
)

set(TROMPELOEIL_BUILD_TESTS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        trompeloeil
        GIT_REPOSITORY https://github.com/rollbear/trompeloeil.git
        GIT_TAG v49
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(Catch2 trompeloeil)

list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")

set(CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH}" PARENT_SCOPE)

add_library(cirmox_test_support INTERFACE)

target_include_directories(cirmox_test_support INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/Support"
)

target_link_libraries(cirmox_test_support INTERFACE
        cirmox_core
        cirmox_testing
)

add_library(cirmox::test_support ALIAS cirmox_test_support)
