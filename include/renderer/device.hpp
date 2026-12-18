#pragma once
#ifndef RENDERER_DEVICE_HPP_
#define RENDERER_DEVICE_HPP_

#include "renderer/instance.hpp"

#include <vulkan/vulkan.h>

#include <optional>
#include <vector>

namespace Renderer
{
    struct QueueFamilyIndices
    {
        std::optional<uint32_t> GraphicsFamily;
        std::optional<uint32_t> PresentFamily;

        bool IsComplete()
        {
            return GraphicsFamily.has_value() && PresentFamily.has_value();
        }
    };

    struct SwapChainSupportDetails
    {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    class Device
    {
    public:
        Device(const Instance& instance);
        ~Device();

        Device(const Device& other) = delete;
        Device(Device&& other) = delete;
        Device& operator=(const Device& other) = delete;
        Device& operator=(const Device&& other) = delete;

        void Create();
        void Destroy();

        void WaitIdle() const;

        [[nodiscard]] const VkDevice& GetLogicalDevice() const;
        [[nodiscard]] const VkPhysicalDevice& GetPhysicalDevice() const;
        [[nodiscard]] const VkQueue& GetGraphicsQueue() const;
        [[nodiscard]] const VkQueue& GetPresentQueue() const;
        [[nodiscard]] uint32_t GetGraphicsQueueFamily() const;
        [[nodiscard]] QueueFamilyIndices FindQueueFamilies() const;
        [[nodiscard]] SwapChainSupportDetails QuerySwapChainSupport() const;

    private:
        VkResult pickPhysicalDevice();
        VkResult createLogicalDevice();

        int rateDeviceSuitability(VkPhysicalDevice device);
        bool isDeviceSuitable();
        bool checkDeviceExtensionSupport();

        const Instance& m_instance;

        VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
        VkDevice m_logicalDevice = VK_NULL_HANDLE;
        VkQueue m_graphicsQueue = VK_NULL_HANDLE;
        VkQueue m_presentQueue = VK_NULL_HANDLE;

        const std::vector<const char*> m_validationLayers = {
            "VK_LAYER_KHRONOS_validation"
        };
        const std::vector<const char*> m_logicalDeviceExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };
    };
} // namespace Renderer

#endif // RENDERER_DEVICE_HPP_
