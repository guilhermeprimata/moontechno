cmake_minimum_required(VERSION 3.20)
project(moontechno C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(MTN_BUILD_TESTS "Build unit tests" ON)
option(MTN_BUILD_TOOLS "Build offline render and verification tools" ON)
option(MTN_ENABLE_SANITIZERS "Enable ASan + UBSan (Linux GCC/Clang)" OFF)
option(MTN_BUILD_WEB "Build Emscripten WebAssembly module" OFF)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Werror)
    if (MTN_ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

file(GLOB_RECURSE MTN_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.c"
)

add_library(mtn_core STATIC ${MTN_CORE_SOURCES})
target_include_directories(mtn_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
)
if (UNIX AND NOT EMSCRIPTEN)
    target_link_libraries(mtn_core PUBLIC m)
endif()

if (MTN_BUILD_TESTS AND NOT EMSCRIPTEN)
    enable_testing()
    add_library(mtn_hal_test STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/test/mtn_hal_test.c"
    )
    target_include_directories(mtn_hal_test PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    )

    function(mtn_add_test name src)
        add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        target_include_directories(${name} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/mtn_test"
            "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        )
        target_link_libraries(${name} PRIVATE mtn_core mtn_hal_test)
        if (UNIX AND NOT APPLE)
            target_link_libraries(${name} PRIVATE m)
        endif()
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    mtn_add_test(test_moontechno_core tests/unit/test_moontechno_core.c)
endif()

if (MTN_BUILD_TOOLS AND NOT EMSCRIPTEN)
    add_executable(mtn_verify "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_suite/mtn_verify.c")
    target_link_libraries(mtn_verify PRIVATE mtn_core)
    if (UNIX AND NOT APPLE)
        target_link_libraries(mtn_verify PRIVATE m)
    endif()
    set_target_properties(mtn_verify PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
endif()

if (EMSCRIPTEN OR MTN_BUILD_WEB)
    add_executable(moontechno_web "${CMAKE_CURRENT_SOURCE_DIR}/platform/web/main_web.c")
    target_include_directories(moontechno_web PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/hal")
    target_link_libraries(moontechno_web PRIVATE mtn_core)
    set_target_properties(moontechno_web PROPERTIES OUTPUT_NAME "moontechno" SUFFIX ".js")
    target_link_options(moontechno_web PRIVATE
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=MoonTechnoModule"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_FUNCTIONS=['_malloc','_free','_mtn_web_init','_mtn_web_process','_mtn_web_service','_mtn_web_render','_mtn_web_fb_rgba','_mtn_web_button','_mtn_web_key','_mtn_web_encoder','_mtn_web_btn_led','_mtn_web_key_led']"
        "-sEXPORTED_RUNTIME_METHODS=['HEAPF32','HEAPU8']"
    )
endif()
