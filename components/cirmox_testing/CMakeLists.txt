set(COMPONENT_ARGS
        INCLUDE_DIRS
        "Public"
        REQUIRES
        "cirmox_core"
)

if (ESP_PLATFORM)
    idf_component_register(${COMPONENT_ARGS})
    target_compile_features(${COMPONENT_LIB} INTERFACE cxx_std_23)
else ()
    include(CirmoxComponent)
    cirmox_component_register(NAME cirmox_testing ${COMPONENT_ARGS})
endif ()
