#pragma once

#ifndef RENDERER_SHADER_HPP_
#define RENDERER_SHADER_HPP_

#include "renderer/device.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <filesystem>
#include <optional>

namespace Renderer
{
    enum class EShaderType : std::uint8_t
    {
        Vertex = VK_SHADER_STAGE_VERTEX_BIT,
        TessellationControl = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT,
        TessellationEvaluation = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
        Geometry = VK_SHADER_STAGE_GEOMETRY_BIT,
        Fragment = VK_SHADER_STAGE_FRAGMENT_BIT,
        Compute = VK_SHADER_STAGE_COMPUTE_BIT
    };

    // "triangle.vert" and "triangle.vert.spv" are vertex shaders.
    [[nodiscard]] std::optional<EShaderType>
    ShaderTypeFromPath(const std::filesystem::path& path);

    struct ShaderInfo
    {
        std::filesystem::path FilePath;
        EShaderType Type;
    };

    class Shader
    {
    public:
        // Throws std::runtime_error when the file is missing or not SPIR-V.
        Shader(const Device& device, const ShaderInfo& shaderInfo);
        ~Shader();

        Shader(const Shader& other) = delete;
        Shader(Shader&& other) = delete;
        Shader& operator=(const Shader& other) = delete;
        Shader& operator=(const Shader&& other) = delete;

        [[nodiscard]] const VkShaderModule& GetModule() const;
        [[nodiscard]] const ShaderInfo& GetInfo() const;
        [[nodiscard]] VkPipelineShaderStageCreateInfo GenerateStageInfo() const;

    private:
        const Device& m_device;
        VkShaderModule m_module = VK_NULL_HANDLE;
        ShaderInfo m_shaderInfo;
    };
} // namespace Renderer

#endif // RENDERER_SHADER_HPP_
