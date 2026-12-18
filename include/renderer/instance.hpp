#pragma once
#ifndef RENDERER_INSTANCE_HPP_
#define RENDERER_INSTANCE_HPP_

#include <vulkan/vulkan.h>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <memory>
#include <vector>

namespace Renderer
{
    class DebugMessanger;

    class Instance
    {
    public:
        Instance(GLFWwindow* window, bool enableValidationLayer);
        ~Instance();

        Instance(const Instance& other) = delete;
        Instance(Instance&& other) = delete;
        Instance& operator=(const Instance& other) = delete;
        Instance& operator=(const Instance&& other) = delete;

        void Create();
        void Destroy();

        [[nodiscard]] const VkInstance& GetInstance() const;
        [[nodiscard]] const VkSurfaceKHR& GetSurface() const;

        // False after Create() when the layer was requested but isn't
        // installed.
        [[nodiscard]] bool IsValidationLayerEnabled() const;

    private:
        [[nodiscard]] bool isValidationLayerAvailable() const;
        void checkGflwRequiredInstanceExtensions(
            const std::vector<const char*>& requiredExtensions);

        GLFWwindow* m_window = nullptr;

        std::unique_ptr<DebugMessanger> m_debugMessanger;

        VkInstance m_instance = VK_NULL_HANDLE;
        VkSurfaceKHR m_surface = VK_NULL_HANDLE;

        const std::vector<const char*> m_validationLayers = {
            "VK_LAYER_KHRONOS_validation"
        };

        bool m_enableValidationLayer = false;
    };
} // namespace Renderer

#endif // RENDERER_INSTANCE_HPP_
