#pragma once
#ifndef RENDERER_PIPELINE_HPP_
#define RENDERER_PIPELINE_HPP_

#include "renderer/device.hpp"
#include "renderer/render_pass.hpp"
#include "renderer/shader.hpp"

#include <vulkan/vulkan.h>

#include <vector>

namespace Renderer
{
    struct PipelineInfo
    {
        const Shader& Vertex;
        const Shader& Fragment;
        // Bytes of push constants, visible to both stages.
        uint32_t PushConstantSize = 0;
        VkCullModeFlags CullMode = VK_CULL_MODE_BACK_BIT;
    };

    class Pipeline
    {
    public:
        Pipeline(const Device& device, const RenderPass& renderPass);
        ~Pipeline();

        Pipeline(const Pipeline& other) = delete;
        Pipeline(Pipeline&& other) = delete;
        Pipeline& operator=(const Pipeline& other) = delete;
        Pipeline& operator=(const Pipeline&& other) = delete;

        // Replaces the current pipeline, which must not be in use any more.
        // On failure the current pipeline is kept.
        void Create(const PipelineInfo& info);
        void Destroy();

        void Bind(VkCommandBuffer commandBuffer) const;
        void PushConstants(VkCommandBuffer commandBuffer, const void* data,
                           uint32_t size) const;

        [[nodiscard]] const VkPipeline& GetGraphicsPipeline() const;
        [[nodiscard]] const VkPipelineLayout& GetLayout() const;

    private:
        const Device& m_device;
        const RenderPass& m_renderPass;

        VkPipeline m_graphicsPipeline = VK_NULL_HANDLE;
        VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
        uint32_t m_pushConstantSize = 0;
    };
} // namespace Renderer

#endif // RENDERER_PIPELINE_HPP_
