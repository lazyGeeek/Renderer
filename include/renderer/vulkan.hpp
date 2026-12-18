#pragma once

#ifndef RENDERER_VULKAN_HPP_
#define RENDERER_VULKAN_HPP_

#include <vulkan/vulkan.h>

#include <GLFW/glfw3.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace Renderer
{
    class CommandBuffers;
    class CommandPool;
    class Device;
    class FrameBuffers;
    class Instance;
    class RenderPass;
    class SwapChain;
    class SyncObject;

    // Presents to a GLFW window created with GLFW_NO_API. A frame is
    // BeginFrame(), recording into the returned command buffer, EndFrame().
    class Vulkan
    {
    public:
        static constexpr uint32_t MaxFramesInFlight = 2;

        explicit Vulkan(GLFWwindow* window);
        ~Vulkan();

        Vulkan(const Vulkan& other) = delete;
        Vulkan(Vulkan&& other) = delete;
        Vulkan& operator=(const Vulkan& other) = delete;
        Vulkan& operator=(const Vulkan&& other) = delete;

        // Throws std::runtime_error when Vulkan can't be set up.
        void Init();

        // Acquires an image and begins its command buffer and the render pass,
        // cleared to clearColor, with a full-window viewport and scissor.
        // Returns VK_NULL_HANDLE when there is nothing to draw into (minimized
        // window, swap chain being rebuilt): skip the frame without
        // EndFrame() then.
        [[nodiscard]] VkCommandBuffer
        BeginFrame(const VkClearColorValue& clearColor);
        // Ends the render pass, submits and presents.
        void EndFrame();

        void SetFramebufferResized();
        void WaitIdle() const;

        [[nodiscard]] bool IsValidationLayerEnabled() const;
        [[nodiscard]] bool IsInitialized() const;

        // After Init().
        [[nodiscard]] const Instance& GetInstance() const;
        [[nodiscard]] const Device& GetDevice() const;
        [[nodiscard]] const SwapChain& GetSwapChain() const;
        [[nodiscard]] const RenderPass& GetRenderPass() const;
        [[nodiscard]] VkExtent2D GetExtent() const;

    private:
        // Returns false while the window has no area.
        bool recreateSwapChain();

        GLFWwindow* m_window = nullptr;
        std::unique_ptr<Instance> m_instance;
        std::unique_ptr<Device> m_device;
        std::unique_ptr<SwapChain> m_swapChain;
        std::unique_ptr<RenderPass> m_renderPass;
        std::unique_ptr<FrameBuffers> m_frameBuffers;
        std::unique_ptr<CommandPool> m_commandPool;
        std::unique_ptr<CommandBuffers> m_commandBuffers;
        std::vector<std::unique_ptr<SyncObject>> m_syncObjects;

        bool m_framebufferResized = false;
        bool m_frameStarted = false;
        uint32_t m_currentFrame = 0;
        uint32_t m_imageIndex = 0;
#ifdef NDEBUG
        static constexpr bool EnableValidationLayer = false;
#else
        static constexpr bool EnableValidationLayer = true;
#endif
    };
} // namespace Renderer

#endif // RENDERER_VULKAN_HPP_
