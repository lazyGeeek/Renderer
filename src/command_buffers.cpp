#include "renderer/command_buffers.hpp"
#include "renderer/sync_object.hpp"

#include <array>
#include <stdexcept>

namespace Renderer
{
    CommandBuffers::CommandBuffers(const Device& device) : m_device { device }
    {}

    void CommandBuffers::Create(const VkCommandPool& commandPool,
                                const size_t size)
    {
        m_commandBuffers.resize(size);

        VkCommandBufferAllocateInfo allocInfo {};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = commandPool;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount =
            static_cast<uint32_t>(m_commandBuffers.size());

        if (vkAllocateCommandBuffers(m_device.GetLogicalDevice(), &allocInfo,
                                     m_commandBuffers.data()) != VK_SUCCESS)
            throw std::runtime_error(
                "[Command Buffers] Failed to allocate command buffers");
    }

    const VkCommandBuffer& CommandBuffers::Get(size_t frameIndex) const
    {
        if (frameIndex >= m_commandBuffers.size())
            throw std::runtime_error(
                "[Command Buffers] Incorrect buffer number");
        return m_commandBuffers[frameIndex];
    }

    void CommandBuffers::Reset(size_t frameIndex) const
    {
        if (vkResetCommandBuffer(Get(frameIndex), 0) != VK_SUCCESS)
            throw std::runtime_error(
                "[Command Buffers] Failed to reset command buffer");
    }

    VkCommandBuffer
    CommandBuffers::Begin(size_t frameIndex,
                          const RenderPassBeginInfo& beginInfo) const
    {
        const VkCommandBuffer commandBuffer = Get(frameIndex);

        VkCommandBufferBeginInfo commandBufferInfo {};
        commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        commandBufferInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        if (vkBeginCommandBuffer(commandBuffer, &commandBufferInfo) !=
            VK_SUCCESS)
            throw std::runtime_error(
                "[Command Buffers] Failed to begin command buffer");

        const VkClearValue clearValue { .color = beginInfo.ClearColor };

        VkRenderPassBeginInfo renderPassInfo {};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = beginInfo.RenderPass;
        renderPassInfo.framebuffer = beginInfo.FrameBuffer;
        renderPassInfo.renderArea.offset = { .x = 0, .y = 0 };
        renderPassInfo.renderArea.extent = beginInfo.Extent;
        renderPassInfo.clearValueCount = 1;
        renderPassInfo.pClearValues = &clearValue;

        vkCmdBeginRenderPass(commandBuffer, &renderPassInfo,
                             VK_SUBPASS_CONTENTS_INLINE);

        const VkViewport viewport {
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(beginInfo.Extent.width),
            .height = static_cast<float>(beginInfo.Extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };
        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

        const VkRect2D scissor { .offset = { .x = 0, .y = 0 },
                                 .extent = beginInfo.Extent };
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        return commandBuffer;
    }

    void CommandBuffers::End(size_t frameIndex) const
    {
        const VkCommandBuffer commandBuffer = Get(frameIndex);
        vkCmdEndRenderPass(commandBuffer);
        if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
            throw std::runtime_error(
                "[Command Buffers] Failed to end command buffer");
    }

    void CommandBuffers::SubmitQueue(size_t frameIndex,
                                     const SyncObject& syncObject,
                                     VkSemaphore renderFinished) const
    {
        const std::array<VkPipelineStageFlags, 1> waitStages = {
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
        };

        VkSubmitInfo submitInfo {};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &syncObject.GetImageAvailableSemaphore();
        submitInfo.pWaitDstStageMask = waitStages.data();
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &Get(frameIndex);
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &renderFinished;

        if (vkQueueSubmit(m_device.GetGraphicsQueue(), 1, &submitInfo,
                          syncObject.GetInFlightFence()) != VK_SUCCESS)
            throw std::runtime_error(
                "[Command Buffers] Failed to submit draw command buffer");
    }
} // namespace Renderer
