#pragma once
#ifndef RENDERER_DEBUG_MESSANGER_HPP_
#define RENDERER_DEBUG_MESSANGER_HPP_

#include <vulkan/vulkan.h>

namespace Renderer
{
    class DebugMessanger
    {
    public:
        // Validation errors reported since the program started.
        [[nodiscard]] static uint32_t GetErrorCount();

        DebugMessanger(const VkInstance& instance);
        ~DebugMessanger();

        DebugMessanger(const DebugMessanger& other) = delete;
        DebugMessanger(DebugMessanger&& other) = delete;
        DebugMessanger& operator=(const DebugMessanger& other) = delete;
        DebugMessanger& operator=(const DebugMessanger&& other) = delete;

        void Create();
        void Destroy();

        static void PopulateDebugMessengerCreateInfo(
            VkDebugUtilsMessengerCreateInfoEXT& createInfo);

    private:
        const VkInstance& m_instance;

        VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;
    };
} // namespace Renderer

#endif // RENDERER_DEBUG_MESSANGER_HPP_
