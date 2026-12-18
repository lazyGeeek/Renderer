#include "renderer/shader.hpp"

#include <array>
#include <format>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace Renderer
{
    namespace
    {
        constexpr std::uint32_t spirvMagic = 0x07230203;

        std::vector<std::uint32_t> readSpirv(const std::filesystem::path& path)
        {
            std::ifstream file(path, std::ios::ate | std::ios::binary);
            if (!file.is_open())
                throw std::runtime_error(
                    std::format("[Shader] Can't open {}", path.string()));

            const auto size = static_cast<std::size_t>(file.tellg());
            if (size == 0 || size % sizeof(std::uint32_t) != 0)
                throw std::runtime_error(
                    std::format("[Shader] {} is not SPIR-V", path.string()));

            std::vector<std::uint32_t> code(size / sizeof(std::uint32_t));
            file.seekg(0);
            file.read(reinterpret_cast<char*>(code.data()),
                      static_cast<std::streamsize>(size));
            if (!file || code.front() != spirvMagic)
                throw std::runtime_error(
                    std::format("[Shader] {} is not SPIR-V", path.string()));
            return code;
        }
    } // namespace

    std::optional<EShaderType>
    ShaderTypeFromPath(const std::filesystem::path& path)
    {
        constexpr std::array<std::pair<std::string_view, EShaderType>, 6>
            extensions { {
                { ".vert", EShaderType::Vertex },
                { ".tesc", EShaderType::TessellationControl },
                { ".tese", EShaderType::TessellationEvaluation },
                { ".geom", EShaderType::Geometry },
                { ".frag", EShaderType::Fragment },
                { ".comp", EShaderType::Compute },
            } };

        std::filesystem::path name = path.filename();
        if (name.extension() == ".spv")
            name = name.stem();

        const std::string extension = name.extension().string();
        for (const auto& [suffix, type] : extensions) {
            if (extension == suffix)
                return type;
        }
        return std::nullopt;
    }

    Shader::Shader(const Device& device, const ShaderInfo& shaderInfo)
        : m_device { device }, m_shaderInfo { shaderInfo }
    {
        const std::vector<std::uint32_t> code = readSpirv(shaderInfo.FilePath);

        VkShaderModuleCreateInfo createInfo {};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = code.size() * sizeof(std::uint32_t);
        createInfo.pCode = code.data();

        if (vkCreateShaderModule(m_device.GetLogicalDevice(), &createInfo,
                                 nullptr, &m_module) != VK_SUCCESS)
            throw std::runtime_error(
                std::format("[Shader] Failed to create a module from {}",
                            shaderInfo.FilePath.string()));
    }

    Shader::~Shader()
    {
        if (m_module != VK_NULL_HANDLE)
            vkDestroyShaderModule(m_device.GetLogicalDevice(), m_module,
                                  nullptr);
    }

    const VkShaderModule& Shader::GetModule() const
    {
        return m_module;
    }

    const ShaderInfo& Shader::GetInfo() const
    {
        return m_shaderInfo;
    }

    VkPipelineShaderStageCreateInfo Shader::GenerateStageInfo() const
    {
        VkPipelineShaderStageCreateInfo shaderStageInfo {};
        shaderStageInfo.sType =
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStageInfo.stage =
            static_cast<VkShaderStageFlagBits>(m_shaderInfo.Type);
        shaderStageInfo.module = m_module;
        shaderStageInfo.pName = "main";
        return shaderStageInfo;
    }
} // namespace Renderer
