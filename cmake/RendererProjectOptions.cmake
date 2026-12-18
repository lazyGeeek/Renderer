include(RendererCheckTools)

if(RENDERER_STRICT AND (CMAKE_BUILD_TYPE STREQUAL "Debug"
        OR "Debug" IN_LIST CMAKE_CONFIGURATION_TYPES))
    renderer_check_clang_tidy()
endif()

if(ENABLE_ASAN AND ENABLE_TSAN)
    message(FATAL_ERROR "Enable only one of ENABLE_ASAN and ENABLE_TSAN.")
endif()

set(RENDERER_INSTRUMENTATION_FLAGS "")
if(ENABLE_ASAN)
    list(APPEND RENDERER_INSTRUMENTATION_FLAGS
        -fsanitize=address,undefined
        -fno-sanitize-recover=all
        -fno-omit-frame-pointer)
endif()
if(ENABLE_TSAN)
    list(APPEND RENDERER_INSTRUMENTATION_FLAGS
        -fsanitize=thread
        -fno-omit-frame-pointer)
endif()
if(ENABLE_COVERAGE)
    list(APPEND RENDERER_INSTRUMENTATION_FLAGS --coverage)
endif()
if(RENDERER_INSTRUMENTATION_FLAGS)
    renderer_check_instrumentation_flags(${RENDERER_INSTRUMENTATION_FLAGS})
endif()

function(renderer_set_project_options target)
    if(RENDERER_STRICT)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /WX)
        else()
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wconversion -Wshadow -Werror)
        endif()

        if(CLANG_TIDY_EXECUTABLE)
            set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY
                "$<$<CONFIG:Debug>:${CLANG_TIDY_EXECUTABLE};--warnings-as-errors=*>")
        endif()
    endif()

    target_compile_options(${target} PRIVATE ${RENDERER_INSTRUMENTATION_FLAGS})
    target_link_options(${target} PRIVATE ${RENDERER_INSTRUMENTATION_FLAGS})

    # Stale .gcda files from an earlier build make the instrumented program fail.
    if(ENABLE_COVERAGE)
        add_custom_command(TARGET ${target} PRE_LINK
            COMMAND "${CMAKE_COMMAND}"
                "-DDIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir"
                -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/RendererRemoveCoverageData.cmake"
            VERBATIM)
    endif()
endfunction()
