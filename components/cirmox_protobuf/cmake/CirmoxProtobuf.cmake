include_guard(GLOBAL)

function(cirmox_protobuf_generate)
    if (NOT CIRMOX_ENABLE_PROTOBUF_GENERATOR)
        return()
    endif ()

    cmake_parse_arguments(
            ARG
            ""
            "NAME;PROTO_DIR;OUTPUT_DIR"
            "PROTOS"
            ${ARGN}
    )

    if (NOT ARG_NAME OR NOT ARG_PROTO_DIR OR NOT ARG_OUTPUT_DIR)
        message(FATAL_ERROR "Invalid Protobuf generator arguments")
    endif ()

    if (NOT ARG_PROTOS)
        file(GLOB ARG_PROTOS CONFIGURE_DEPENDS
                RELATIVE "${ARG_PROTO_DIR}"
                "${ARG_PROTO_DIR}/*.proto"
        )
    endif ()

    if (NOT ARG_PROTOS)
        message(WARNING "No Protobuf files found in ${ARG_PROTO_DIR}")
        return()
    endif ()

    if (NOT EXISTS "${CIRMOX_NANOPB_GENERATOR}")
        message(FATAL_ERROR "Nanopb generator not found: ${CIRMOX_NANOPB_GENERATOR}")
    endif ()

    if (ESP_PLATFORM)
        idf_build_get_property(NANOPB_PYTHON PYTHON)
    else ()
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        set(NANOPB_PYTHON "${Python3_EXECUTABLE}")
    endif ()

    add_custom_target(${ARG_NAME}
            COMMAND ${CMAKE_COMMAND} -E make_directory "${ARG_OUTPUT_DIR}"
            COMMAND "${NANOPB_PYTHON}"
            "${CIRMOX_NANOPB_GENERATOR}"
            -I "${ARG_PROTO_DIR}"
            -D "${ARG_OUTPUT_DIR}"
            ${ARG_PROTOS}
            WORKING_DIRECTORY "${ARG_PROTO_DIR}"
            COMMENT "Generating Nanopb sources: ${ARG_NAME}"
            VERBATIM
    )
endfunction()
