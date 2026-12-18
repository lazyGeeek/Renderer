set(RENDERER_GLFW_INCLUDE_DIR "" CACHE PATH
    "Folder containing GLFW/glfw3.h (optional search hint)")

# find_library() cannot evaluate $<CONFIG>: expand it for each configuration.
function(renderer_binary_output_dirs out_var)
    if(CMAKE_CONFIGURATION_TYPES)
        set(configs ${CMAKE_CONFIGURATION_TYPES})
    else()
        set(configs "${CMAKE_BUILD_TYPE}")
    endif()

    set(dirs "")
    foreach(kind IN ITEMS LIBRARY RUNTIME ARCHIVE)
        foreach(config IN LISTS configs)
            string(TOUPPER "${config}" config_upper)
            foreach(dir IN ITEMS "${CMAKE_${kind}_OUTPUT_DIRECTORY}"
                                 "${CMAKE_${kind}_OUTPUT_DIRECTORY_${config_upper}}")
                if(dir)
                    string(REPLACE "$<CONFIG>" "${config}" dir "${dir}")
                    list(APPEND dirs "${dir}")
                endif()
            endforeach()
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES dirs)
    set(${out_var} "${dirs}" PARENT_SCOPE)
endfunction()

# ---- 1. A parent's target ----------------------------------------------------

if(TARGET glfw)
    add_library(Renderer::glfw ALIAS glfw)
    message(STATUS "Renderer uses GLFW from the target 'glfw'")
    return()
endif()

# ---- 2. The build's binary output folder ------------------------------------

renderer_binary_output_dirs(renderer_output_dirs)
if(renderer_output_dirs)
    find_library(RENDERER_GLFW_LIBRARY NAMES glfw glfw3dll glfw3
        PATHS ${renderer_output_dirs} NO_DEFAULT_PATH NO_CACHE)
endif()
find_path(RENDERER_GLFW_INCLUDE NAMES GLFW/glfw3.h
    HINTS "${RENDERER_GLFW_INCLUDE_DIR}" NO_CACHE)

if(RENDERER_GLFW_LIBRARY AND RENDERER_GLFW_INCLUDE)
    add_library(renderer_glfw SHARED IMPORTED GLOBAL)
    set_target_properties(renderer_glfw PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${RENDERER_GLFW_INCLUDE}")
    if(WIN32)
        cmake_path(GET RENDERER_GLFW_LIBRARY PARENT_PATH renderer_glfw_dir)
        file(GLOB renderer_glfw_dll "${renderer_glfw_dir}/glfw*.dll")
        set_target_properties(renderer_glfw PROPERTIES
            IMPORTED_IMPLIB "${RENDERER_GLFW_LIBRARY}"
            IMPORTED_LOCATION "${renderer_glfw_dll}")
    else()
        set_target_properties(renderer_glfw PROPERTIES
            IMPORTED_LOCATION "${RENDERER_GLFW_LIBRARY}")
    endif()
    add_library(Renderer::glfw ALIAS renderer_glfw)
    message(STATUS "Renderer uses GLFW ${RENDERER_GLFW_LIBRARY} (headers: ${RENDERER_GLFW_INCLUDE})")
    return()
endif()

# ---- 3. An installed GLFW ----------------------------------------------------

find_package(glfw3 3.3 CONFIG QUIET)
if(TARGET glfw)
    add_library(Renderer::glfw ALIAS glfw)
    message(STATUS "Renderer uses the installed GLFW ${glfw3_VERSION}")
    return()
endif()

if(RENDERER_GLFW_LIBRARY)
    set(renderer_glfw_found "Found ${RENDERER_GLFW_LIBRARY}, but not GLFW/glfw3.h.")
elseif(RENDERER_GLFW_INCLUDE)
    string(CONCAT renderer_glfw_found "Found the headers in ${RENDERER_GLFW_INCLUDE}, "
        "but no GLFW library in the binary output folder.")
else()
    set(renderer_glfw_found "Found neither its library nor its headers.")
endif()
list(JOIN renderer_output_dirs "\n    " renderer_output_dirs_text)
message(FATAL_ERROR
    "Renderer needs GLFW 3.3+. ${renderer_glfw_found}\n"
    "Either:\n"
    "  - put the GLFW library in the binary output folder:\n"
    "    ${renderer_output_dirs_text}\n"
    "    and point to its headers with -DRENDERER_GLFW_INCLUDE_DIR=<dir with "
    "GLFW/glfw3.h> (or CMAKE_INCLUDE_PATH / CMAKE_PREFIX_PATH), or\n"
    "  - install GLFW (e.g. libglfw3-dev) or set glfw3_DIR, or\n"
    "  - define a 'glfw' target before adding Renderer.")
