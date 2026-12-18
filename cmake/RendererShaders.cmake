include_guard(GLOBAL)

option(RENDERER_FETCH_GLSLANG
    "Build glslang from source when neither glslc nor glslang is installed" ON)
find_program(RENDERER_GLSLC_EXECUTABLE NAMES glslc HINTS "$ENV{VULKAN_SDK}/bin"
    DOC "glslc, the GLSL to SPIR-V compiler")
find_program(RENDERER_GLSLANG_EXECUTABLE NAMES glslang glslangValidator
    HINTS "$ENV{VULKAN_SDK}/bin" DOC "glslang, the GLSL to SPIR-V compiler")

function(_renderer_fetch_glslang)
    include(FetchContent)

    set(version 16.7.0)
    set(sha256 68b6beb0d4575fdac61b0530a46a427993543124f751fd08954048b4bf6ec04e)

    set(BUILD_EXTERNAL OFF)
    set(BUILD_SHARED_LIBS OFF)
    set(ENABLE_OPT OFF)
    set(ENABLE_HLSL OFF)
    set(ENABLE_GLSLANG_JS OFF)
    set(ENABLE_GLSLANG_BINARIES ON)
    set(GLSLANG_TESTS OFF)
    set(GLSLANG_ENABLE_INSTALL OFF)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/_deps/glslang-bin")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/_deps/glslang-bin")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/_deps/glslang-bin")

    FetchContent_Declare(glslang
        URL "https://github.com/KhronosGroup/glslang/archive/refs/tags/${version}.tar.gz"
        URL_HASH SHA256=${sha256}
        DOWNLOAD_EXTRACT_TIMESTAMP ON
        SYSTEM)
    FetchContent_MakeAvailable(glslang)
endfunction()

function(_renderer_resolve_shader_compiler)
    get_property(resolved GLOBAL PROPERTY RENDERER_SHADER_COMPILER SET)
    if(resolved)
        return()
    endif()

    if(RENDERER_GLSLC_EXECUTABLE)
        set(kind glslc)
        set(command "${RENDERER_GLSLC_EXECUTABLE}")
    elseif(RENDERER_GLSLANG_EXECUTABLE)
        set(kind glslang)
        set(command "${RENDERER_GLSLANG_EXECUTABLE}")
    elseif(RENDERER_FETCH_GLSLANG)
        if(NOT TARGET glslang-standalone)
            _renderer_fetch_glslang()
        endif()
        set(kind glslang)
        set(command "$<TARGET_FILE:glslang-standalone>")
    else()
        message(FATAL_ERROR
            "No shader compiler: install the Vulkan SDK (or the glslc or "
            "glslang-tools package), set RENDERER_GLSLC_EXECUTABLE, or "
            "turn RENDERER_FETCH_GLSLANG on.")
    endif()

    message(STATUS "Renderer compiles shaders with ${kind}: ${command}")
    set_property(GLOBAL PROPERTY RENDERER_SHADER_COMPILER "${kind}")
    set_property(GLOBAL PROPERTY RENDERER_SHADER_COMPILER_COMMAND "${command}")
endfunction()

# renderer_add_shaders(<target> [SOURCE_DIR <dir>] [DESTINATION <dir>])
#
# Compiles every shader under SOURCE_DIR (default: shaders/ next to the calling
# CMakeLists.txt) to <DESTINATION>/<relative path>.spv, e.g. triangle.vert to
# Shaders/triangle.vert.spv. DESTINATION defaults to Shaders/ in the runtime
# output directory. The shaders build with <target>, or alone through the
# <target>_shaders and shaders targets.
function(renderer_add_shaders target)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "SOURCE_DIR;DESTINATION" "")

    if(NOT arg_SOURCE_DIR)
        set(arg_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
    endif()
    cmake_path(ABSOLUTE_PATH arg_SOURCE_DIR NORMALIZE)
    if(NOT arg_DESTINATION)
        if(CMAKE_RUNTIME_OUTPUT_DIRECTORY)
            set(arg_DESTINATION "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders")
        else()
            set(arg_DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/Shaders")
        endif()
    endif()

    set(patterns "")
    foreach(extension IN ITEMS vert frag geom comp tesc tese)
        list(APPEND patterns "${arg_SOURCE_DIR}/*.${extension}")
    endforeach()
    file(GLOB_RECURSE sources CONFIGURE_DEPENDS ${patterns})
    file(GLOB_RECURSE all_files CONFIGURE_DEPENDS "${arg_SOURCE_DIR}/*")
    if(NOT sources)
        message(FATAL_ERROR "renderer_add_shaders: no shaders in ${arg_SOURCE_DIR}")
    endif()

    _renderer_resolve_shader_compiler()
    get_property(kind GLOBAL PROPERTY RENDERER_SHADER_COMPILER)
    get_property(compiler GLOBAL PROPERTY RENDERER_SHADER_COMPILER_COMMAND)

    set(outputs "")
    foreach(source IN LISTS sources)
        cmake_path(RELATIVE_PATH source BASE_DIRECTORY "${arg_SOURCE_DIR}"
            OUTPUT_VARIABLE relative)
        set(spv "${arg_DESTINATION}/${relative}.spv")
        cmake_path(GET spv PARENT_PATH spv_dir)
        set(depfile "${CMAKE_CURRENT_BINARY_DIR}/shaders/${relative}.d")
        cmake_path(GET depfile PARENT_PATH depfile_dir)

        if(kind STREQUAL "glslc")
            set(compile "${compiler}" --target-env=vulkan1.3
                "$<IF:$<CONFIG:Debug>,-g,-O>" "-I${arg_SOURCE_DIR}"
                -MD -MF "${depfile}" -o "${spv}" "${source}")
        else()
            set(compile "${compiler}" -V --target-env vulkan1.3
                "$<$<CONFIG:Debug>:-g>" "-I${arg_SOURCE_DIR}"
                --depfile "${depfile}" -o "${spv}" "${source}")
        endif()

        add_custom_command(OUTPUT "${spv}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${spv_dir}" "${depfile_dir}"
            COMMAND ${compile}
            DEPENDS "${source}"
            DEPFILE "${depfile}"
            COMMENT "Compiling shader ${relative}"
            COMMAND_EXPAND_LISTS VERBATIM)
        list(APPEND outputs "${spv}")
    endforeach()

    add_custom_target(${target}_shaders DEPENDS ${outputs} SOURCES ${all_files})
    if(kind STREQUAL "glslang" AND TARGET glslang-standalone
            AND NOT RENDERER_GLSLANG_EXECUTABLE)
        add_dependencies(${target}_shaders glslang-standalone)
    endif()
    add_dependencies(${target} ${target}_shaders)

    if(NOT TARGET shaders)
        add_custom_target(shaders)
    endif()
    add_dependencies(shaders ${target}_shaders)
endfunction()
