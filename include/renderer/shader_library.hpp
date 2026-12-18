#pragma once

#ifndef RENDERER_SHADER_LIBRARY_HPP_
#define RENDERER_SHADER_LIBRARY_HPP_

#include "renderer/device.hpp"
#include "renderer/shader.hpp"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace Renderer
{
    // Loads compiled shaders by name from one folder and keeps them:
    // Load("triangle.vert") reads <directory>/triangle.vert.spv, the output of
    // renderer_add_shaders() for shaders/triangle.vert.
    class ShaderLibrary
    {
    public:
        ShaderLibrary(const Device& device, std::filesystem::path directory);
        ~ShaderLibrary() = default;

        ShaderLibrary(const ShaderLibrary& other) = delete;
        ShaderLibrary(ShaderLibrary&& other) = delete;
        ShaderLibrary& operator=(const ShaderLibrary& other) = delete;
        ShaderLibrary& operator=(const ShaderLibrary&& other) = delete;

        // The stage comes from the name. Throws std::runtime_error when the
        // name has no stage or the file is missing or not SPIR-V.
        [[nodiscard]] const Shader& Load(std::string_view name);

        // Returns true when the file of a shader passed to Load(), loaded or
        // not, was rewritten. Those shaders are dropped, so references to
        // them become invalid and the next Load() reads the new file.
        [[nodiscard]] bool PollChanges();

        [[nodiscard]] std::filesystem::path
        GetPath(std::string_view name) const;
        [[nodiscard]] const std::filesystem::path& GetDirectory() const;
        [[nodiscard]] bool IsLoaded(std::string_view name) const;
        void Clear();

    private:
        struct Entry
        {
            std::unique_ptr<Renderer::Shader> Program;
            std::filesystem::file_time_type WriteTime =
                std::filesystem::file_time_type::min();
        };

        const Device& m_device;
        std::filesystem::path m_directory;
        std::map<std::string, Entry, std::less<>> m_shaders;
    };
} // namespace Renderer

#endif // RENDERER_SHADER_LIBRARY_HPP_
