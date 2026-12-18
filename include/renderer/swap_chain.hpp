#pragma once
#ifndef RENDERER_SWAP_CHAIN_HPP_
#define RENDERER_SWAP_CHAIN_HPP_

#include "renderer/device.hpp"
#include "renderer/instance.hpp"

#include <vulkan/vulkan.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <vector>

namespace Renderer
{
    class SwapChain
    {
    public:
        SwapChain(GLFWwindow* window, const Device& device,
                  const Instance& instance);
        ~SwapChain();

        SwapChain(const SwapChain& other) = delete;
        SwapChain(SwapChain&& other) = delete;
        SwapChain& operator=(const SwapChain& other) = delete;
        SwapChain& operator=(const SwapChain&& other) = delete;

        void Create();
        void Clear();
        // Waits for the device, then rebuilds the swap chain at the window's
        // current size, which must not be zero.
        void Recreate();

        // Waits for GetRenderFinishedSemaphore(imageIndex).
        [[nodiscard]] VkResult PresentKHR(uint32_t imageIndex) const;

        [[nodiscard]] const VkSwapchainKHR& GetSwapChainKHR() const;
        [[nodiscard]] const VkFormat& GetImageFormat() const;
        [[nodiscard]] const VkExtent2D& GetExtent() const;

        [[nodiscard]] const std::vector<VkImageView>& GetImageViews() const;
        [[nodiscard]] uint32_t GetImageCount() const;
        [[nodiscard]] uint32_t GetMinImageCount() const;
        // One per image: presentation holds it until the image is acquired
        // again.
        [[nodiscard]] const VkSemaphore&
        GetRenderFinishedSemaphore(uint32_t imageIndex) const;

    private:
        void createImageViews();

        VkSurfaceFormatKHR chooseSwapSurfaceFormat(
            const std::vector<VkSurfaceFormatKHR>& availableFormats);
        VkPresentModeKHR chooseSwapPresentMode(
            const std::vector<VkPresentModeKHR>& availablePresentModes);
        VkExtent2D
        chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);

        GLFWwindow* m_window = nullptr;
        const Device& m_device;
        const Instance& m_instance;

        VkSwapchainKHR m_swapChain = VK_NULL_HANDLE;

        std::vector<VkImage> m_swapChainImages;
        std::vector<VkImageView> m_swapChainImageViews;
        std::vector<VkSemaphore> m_renderFinishedSemaphores;
        uint32_t m_minImageCount = 0;
        VkFormat m_swapChainImageFormat;
        VkExtent2D m_swapChainExtent;
    };
} // namespace Renderer

#endif // RENDERER_SWAP_CHAIN_HPP_
