include_guard(GLOBAL)

include(CirmoxSanitizers)

if (CIRMOX_BUILD_TESTS)
    include(Catch)
endif ()

function(cirmox_component_tests)
    if (NOT CIRMOX_BUILD_TESTS)
        return()
    endif ()

    cmake_parse_arguments(
            ARG
            ""
            "NAME"
            "SRCS;LIBRARIES;INCLUDE_DIRS"
            ${ARGN}
    )

    if (NOT ARG_NAME)
        message(FATAL_ERROR "Cirmox test component NAME is required")
    endif ()

    if (NOT TARGET ${ARG_NAME})
        message(FATAL_ERROR "Cirmox component '${ARG_NAME}' does not exist")
    endif ()

    set(TEST_TARGET "${ARG_NAME}_tests")
    set(TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Tests")

    file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS
            "${TEST_DIR}/*.cpp"
            "${TEST_DIR}/*.c"
    )

    foreach (SOURCE IN LISTS ARG_SRCS)
        cmake_path(ABSOLUTE_PATH SOURCE NORMALIZE)
        list(APPEND TEST_SOURCES "${SOURCE}")
    endforeach ()

    list(REMOVE_DUPLICATES TEST_SOURCES)

    if (NOT TEST_SOURCES)
        return()
    endif ()

    add_executable(${TEST_TARGET} ${TEST_SOURCES})

    target_compile_features(${TEST_TARGET} PRIVATE cxx_std_23)

    target_include_directories(${TEST_TARGET} PRIVATE
            "${TEST_DIR}"
            ${ARG_INCLUDE_DIRS}
    )

    target_link_libraries(${TEST_TARGET} PRIVATE
            ${ARG_NAME}
            cirmox_testing
            cirmox::test_support
            Catch2::Catch2WithMain
            ${ARG_LIBRARIES}
    )

    cirmox_enable_sanitizers(${TEST_TARGET})

    catch_discover_tests(${TEST_TARGET}
            TEST_PREFIX "${ARG_NAME}."
    )

endfunction()
