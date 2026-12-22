idf_component_register(
        SRC_DIRS
        "Private/Concurrency"
        "Private/Memory"
        "Private/Hash"
        "Private/Messaging"
        "Private/Time"
        INCLUDE_DIRS
        "Public"
        REQUIRES
        "cirmox_core"
        "freertos"
        "heap"
        "esp_rom"
        "esp_driver_uart"
        "esp_timer"
        "esp-idf-lib__ds3231"
        WHOLE_ARCHIVE
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_23)

idf_component_get_property(CIRMOX_CORE_LIB cirmox_core COMPONENT_LIB)

# Replace CRC algorithm
target_compile_definitions(${CIRMOX_CORE_LIB} PRIVATE CIRMOX_CUSTOM_CRC32)
target_compile_definitions(${COMPONENT_LIB} PRIVATE CIRMOX_CUSTOM_CRC32)
