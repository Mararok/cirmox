set(COMPONENT_ARGS
        SRC_DIRS
        "Private/Memory"
        "Private/Module"
        "Private/Serialization"
        "Private/Messaging"
        "Private/Messaging/Internal"
        "Private/Messaging/Transport"
        "Private/Concurrency"
        "Private/Encoding"
        "Private/Hash"
        "Private/Framing"
        "Private/Util"
        "Private/Time"
        INCLUDE_DIRS
        "Public"
        PRIV_INCLUDE_DIRS
        "Private"
)

if (ESP_PLATFORM)
    idf_component_register(${COMPONENT_ARGS})
    target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_23)
else ()
    include(cmake/CirmoxComponent.cmake)
    include(CirmoxTests)

    cirmox_component_register(NAME cirmox_core ${COMPONENT_ARGS})
    cirmox_component_tests(NAME cirmox_core
            LIBRARIES
            trompeloeil::trompeloeil
    )
endif ()
