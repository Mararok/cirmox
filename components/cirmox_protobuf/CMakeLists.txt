set(NANOPB_DIRS "")

if (NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(CMake/FetchNanopb.cmake)
    set(NANOPB_DIRS "${CIRMOX_NANOPB_ROOT}")
endif ()

set(COMPONENT_ARGS
        SRC_DIRS
        "Private/Serialization"
        "Private/Messaging"
        ${NANOPB_DIRS}
        INCLUDE_DIRS
        "Public"
        ${NANOPB_DIRS}
        PRIV_INCLUDE_DIRS
        "Private"
        REQUIRES
        "cirmox_core"
)

if (ESP_PLATFORM)
    idf_component_register(${COMPONENT_ARGS})
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_23)
else ()
    include(CirmoxComponent)
    include(CirmoxTests)
    include(CirmoxProtobuf)

    cirmox_component_register(NAME cirmox_protobuf ${COMPONENT_ARGS})

    cirmox_protobuf_generate(
            NAME cirmox_protobuf_generate
            PROTO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Proto"
            OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Private/Messaging"
    )

    cirmox_component_tests(NAME cirmox_protobuf)

    if (CIRMOX_BUILD_TESTS)
        cirmox_protobuf_generate(
                NAME cirmox_protobuf_generate_tests
                PROTO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Fixtures"
                OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Fixtures"
        )
    endif ()
endif ()
