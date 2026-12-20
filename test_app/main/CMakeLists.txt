set(CIRMOX_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

idf_component_register(
        SRCS "Main.cpp" ${TEST_SOURCES}
        INCLUDE_DIRS "."
        PRIV_REQUIRES
        cirmox_core
        cirmox_testing
        cirmox_platform_esp
        cirmox_protobuf
        espressif__catch2
        WHOLE_ARCHIVE
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_23)
