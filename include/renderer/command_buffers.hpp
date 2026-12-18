#pragma once

#ifndef RENDERER_COMMAND_BUFFERS_HPP_
#define RENDERER_COMMAND_BUFFERS_HPP_

#include "renderer/device.hpp"

#include <vulkan/vulkan.h>

#include <vector>

namespace Renderer
{
    class SyncObject;

    struct RenderPassBeginInfo
    {
        VkFramebuffer FrameBuffer = VK_NULL_HANDLE;
        VkRenderPass RenderPass = VK_NULL_HANDLE;
        VkExtent2D Extent {};
        VkClearColorValue ClearColor {};
    };

    // One primary command buffer per frame in flight.
    class CommandBuffers
    {
    public:
        CommandBuffers(const Device& device);
        ~CommandBuffers() = default;

        CommandBuffers(const CommandBuffers& other) = delete;
        CommandBuffers(CommandBuffers&& other) = delete;
        CommandBuffers& operator=(const CommandBuffers& other) = delete;
        CommandBuffers& operator=(const CommandBuffers&& other) = delete;

        void Create(const VkCommandPool& commandPool, size_t size);

        [[nodiscard]] const VkCommandBuffer& Get(size_t frameIndex) const;
        void Reset(size_t frameIndex) const;

        // Begins the command buffer and the render pass, and sets a viewport
        // and scissor covering the whole extent.
        [[nodiscard]] VkCommandBuffer
        Begin(size_t frameIndex, const RenderPassBeginInfo& beginInfo) const;
        // Ends the render pass and the command buffer.
        void End(size_t frameIndex) const;

        // Waits for the frame's image, signals renderFinished and the fence.
        void SubmitQueue(size_t frameIndex, const SyncObject& syncObject,
                         VkSemaphore renderFinished) const;

    private:
        const Device& m_device;
        std::vector<VkCommandBuffer> m_commandBuffers;
    };
} // namespace Renderer

#endif // RENDERER_COMMAND_BUFFERS_HPP_
