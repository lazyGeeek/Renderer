find_package(Vulkan REQUIRED)

include(RendererGlfw)

# ---- Linking -----------------------------------------------------------------

function(renderer_link_thirdparty target)
    target_compile_definitions(${target} PUBLIC GLFW_INCLUDE_NONE)
    target_link_libraries(${target} PUBLIC Renderer::glfw Vulkan::Vulkan)

    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "$<TARGET_FILE:Renderer::glfw>" "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()
