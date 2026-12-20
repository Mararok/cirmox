include_guard(GLOBAL)

include(CirmoxSanitizers)

function(cirmox_component_register)
    cmake_parse_arguments(
            ARG
            ""
            "NAME"
            "SRCS;SRC_DIRS;INCLUDE_DIRS;PRIV_INCLUDE_DIRS;REQUIRES;PRIV_REQUIRES"
            ${ARGN}
    )

    if (NOT ARG_NAME)
        message(FATAL_ERROR "Cirmox component NAME is required")
    endif ()

    set(SOURCES)

    foreach (SOURCE IN LISTS ARG_SRCS)
        cmake_path(ABSOLUTE_PATH SOURCE NORMALIZE)
        list(APPEND SOURCES "${SOURCE}")
    endforeach ()

    foreach (DIR IN LISTS ARG_SRC_DIRS)
        cmake_path(ABSOLUTE_PATH DIR NORMALIZE)

        file(GLOB DIR_SOURCES CONFIGURE_DEPENDS
                "${DIR}/*.cpp"
                "${DIR}/*.c"
        )

        list(APPEND SOURCES ${DIR_SOURCES})
    endforeach ()

    list(REMOVE_DUPLICATES SOURCES)

    if (SOURCES)
        add_library(${ARG_NAME} STATIC ${SOURCES})

        set(SCOPE PUBLIC)
    else ()
        add_library(${ARG_NAME} INTERFACE)

        set(SCOPE INTERFACE)
    endif ()

    target_include_directories(${ARG_NAME} ${SCOPE} ${ARG_INCLUDE_DIRS})
    target_link_libraries(${ARG_NAME} ${SCOPE} ${ARG_REQUIRES})
    target_compile_features(${ARG_NAME} ${SCOPE} cxx_std_23)

    if (SOURCES)
        target_include_directories(${ARG_NAME} PRIVATE ${ARG_PRIV_INCLUDE_DIRS})
        target_link_libraries(${ARG_NAME} PRIVATE ${ARG_PRIV_REQUIRES})

        cirmox_enable_sanitizers(${ARG_NAME})
    elseif (ARG_PRIV_INCLUDE_DIRS OR ARG_PRIV_REQUIRES)
        message(FATAL_ERROR "Header-only component ${ARG_NAME} cannot have private dependencies or include directories")
    endif ()

    string(REGEX REPLACE "^cirmox_" "" ALIAS_NAME "${ARG_NAME}")
    add_library(cirmox::${ALIAS_NAME} ALIAS ${ARG_NAME})
endfunction()
