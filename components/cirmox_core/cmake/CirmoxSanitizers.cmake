include_guard(GLOBAL)

include(CheckCXXSourceCompiles)

function(cirmox_enable_sanitizers TARGET_NAME)

    if (NOT CIRMOX_ENABLE_SANITIZERS AND NOT CIRMOX_ENABLE_TSAN)
        return()
    endif ()

    if (CIRMOX_ENABLE_SANITIZERS AND CIRMOX_ENABLE_TSAN)
        message(FATAL_ERROR "ASan/UBSan and TSan cannot be enabled simultaneously")
    endif ()

    if (CIRMOX_ENABLE_TSAN)
        set(SANITIZER_FLAGS "-fsanitize=thread")
        set(CHECK_VARIABLE CIRMOX_TSAN_SUPPORTED)
    else ()
        set(SANITIZER_FLAGS "-fsanitize=address,undefined")
        set(CHECK_VARIABLE CIRMOX_ASAN_UBSAN_SUPPORTED)
    endif ()

    set(CMAKE_REQUIRED_FLAGS "${SANITIZER_FLAGS}")
    set(CMAKE_REQUIRED_LINK_OPTIONS "${SANITIZER_FLAGS}")

    check_cxx_source_compiles("int main() { return 0; }" ${CHECK_VARIABLE})

    if (NOT ${CHECK_VARIABLE})
        message(FATAL_ERROR "Sanitizer ${SANITIZER_FLAGS} is not supported by the current toolchain")
    endif ()

    target_compile_options(${TARGET_NAME} PRIVATE
            ${SANITIZER_FLAGS}
            -fno-omit-frame-pointer
    )

    target_link_options(${TARGET_NAME} PUBLIC
            ${SANITIZER_FLAGS}
    )
endfunction()
